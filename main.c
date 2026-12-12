/* main.c - point d'entree.
   Par defaut : version CONSOLE (prototypage et tests).
   Avec -DUSE_GUI (et interface.c + Raylib) : version graphique. */

#include <stdio.h>
#include <stdlib.h>
#include "structures.h"
#include "game.h"
#include "evidence.h"
#include "interrogation.h"
#include "investigation.h"

#ifdef USE_GUI
#include "interface.h"

int main(void)
{
    return interface_lancer();
}

#else  /* ================= VERSION CONSOLE ================= */

static int lire_entier(const char *invite, int min, int max)
{
    char buf[64];
    int v;
    for (;;) {
        printf("%s", invite);
        if (!fgets(buf, sizeof buf, stdin)) exit(0);
        if (sscanf(buf, "%d", &v) == 1 && v >= min && v <= max) return v;
        printf("Choix invalide (%d a %d).\n", min, max);
    }
}

static void afficher_statut(const Game *g)
{
    printf("\n--------------------------------------------\n");
    printf(" Difficulte : %s | Piece : %s\n",
           nom_difficulte(g->difficulte), nom_piece(g->piece_courante));
    printf(" Questions restantes : %d | Accusations restantes : %d | Indices : %d/%d\n",
           g->questions_restantes, g->accusations_restantes,
           nb_indices_decouverts(g), NB_INDICES_PARTIE);
    printf("--------------------------------------------\n");
}

static void afficher_suspects(const Game *g)
{
    for (int i = 0; i < NB_SUSPECTS; i++)
        printf("  %d. %-8s (%s) - pression : %d\n", i + 1,
               g->suspects[i].nom, g->suspects[i].role, g->suspects[i].pression);
}

static void menu_explorer(Game *g)
{
    for (int i = 0; i < NB_PIECES; i++)
        printf("  %d. %s\n", i + 1, nom_piece((Piece)i));
    int c = lire_entier("Piece (0 = retour) : ", 0, NB_PIECES);
    if (c == 0) return;

    int auto_n = visiter_piece(g, (Piece)(c - 1));
    printf("\nVous entrez dans : %s\n", nom_piece(g->piece_courante));

    if (g->difficulte == EASY) {
        if (auto_n > 0)
            printf("%d indice(s) apparaissent et sont ajoutes a l'inventaire.\n", auto_n);
        else
            printf("Rien de nouveau ici.\n");
        return;
    }

    for (;;) {
        int ids[NB_INDICES_PARTIE];
        int n = 0;
        for (int i = 0; i < NB_INDICES_PARTIE; i++)
            if (indice_disponible(g, i)) ids[n++] = i;

        if (n == 0) { printf("Rien (de plus) a examiner ici.\n"); return; }

        printf("Objets a examiner :\n");
        for (int j = 0; j < n; j++)
            printf("  %d. %s\n", j + 1, g->indices[ids[j]].nom);

        int r = lire_entier("Collecter (0 = sortir) : ", 0, n);
        if (r == 0) return;
        if (collecter_indice(g, ids[r - 1]) == 0)
            printf("Indice collecte : %s\n  %s\n",
                   g->indices[ids[r - 1]].nom, g->indices[ids[r - 1]].description);
    }
}

static void menu_interroger(Game *g)
{
    char rep[512];

    if (g->questions_restantes <= 0) {
        printf("Plus de questions disponibles : interrogatoires bloques.\n");
        return;
    }
    afficher_suspects(g);
    int s = lire_entier("Suspect (0 = retour) : ", 0, NB_SUSPECTS);
    if (s == 0) return;
    s--;

    for (int q = 0; q < NB_QUESTIONS; q++)
        printf("  %d. %s%s\n", q + 1, texte_question(g, q),
               g->historique[s][q] ? "  [deja posee]" : "");
    printf("  %d. Presenter une preuve\n", NB_QUESTIONS + 1);

    int c = lire_entier("Choix (0 = retour) : ", 0, NB_QUESTIONS + 1);
    if (c == 0) return;

    int code;
    if (c <= NB_QUESTIONS) {
        code = interroger(g, s, c - 1, rep, sizeof rep);
    } else {
        if (nb_indices_decouverts(g) == 0) {
            printf("Vous n'avez aucun indice a presenter.\n");
            return;
        }
        consulter_indices(g);
        int num = lire_entier("Numero de l'indice (0 = retour) : ", 0, NB_INDICES_PARTIE);
        if (num == 0) return;
        code = presenter_preuve(g, s, num - 1, rep, sizeof rep);
    }

    switch (code) {
    case 0:  printf("\n%s\n", rep);                                     break;
    case -2: printf("Quota de questions epuise.\n");                    break;
    case -3: printf("Deja fait pour ce suspect : ca ne compte pas.\n"); break;
    case -4: printf("Cet indice n'est pas encore decouvert.\n");        break;
    default: printf("Action invalide.\n");                              break;
    }
}

static void afficher_analyse(Game *g)
{
    Analyse a;
    investigation_analyser(g, &a);

    printf("\n========== ANALYSE IA ==========\n");
    if (g->params.score_visible) {
        printf("Scores de suspicion (classement) :\n");
        for (int r = 0; r < NB_SUSPECTS; r++) {
            int s = a.rang[r];
            printf("  %d. %-8s %3d%%\n", r + 1, g->suspects[s].nom, a.scores[s]);
        }
    } else {
        printf("Scores masques en difficulte Hard.\n");
    }

    printf("\nContradictions detectees :\n");
    if (a.nb_contradictions == 0) printf("  (aucune)\n");
    for (int i = 0; i < a.nb_contradictions; i++)
        printf("  [!] %s\n", a.contradictions[i].texte);

    printf("\nQuestions suggerees :\n");
    if (a.nb_suggestions == 0) printf("  (aucune)\n");
    for (int i = 0; i < a.nb_suggestions; i++)
        printf("  - %s\n", a.suggestions[i].texte);

    if (g->params.score_visible) printf("\nConclusion : %s\n", a.conclusion);

    /* chainage arriere sur le suspect le plus suspect (aide forte/moyenne) */
    if (g->params.aide_ia != AIDE_FAIBLE && a.scores[a.rang[0]] > 0) {
        Verification v[MAX_VERIFS];
        int n = ai_chainage_arriere(g, a.rang[0], v, MAX_VERIFS);
        if (n > 0) {
            printf("\nPour confirmer que %s est coupable, il faut encore :\n",
                   g->suspects[a.rang[0]].nom);
            for (int i = 0; i < n; i++) printf("  * %s\n", v[i].texte);
        }
    }
}

static void menu_accuser(Game *g)
{
    afficher_suspects(g);
    int s = lire_entier("Qui accusez-vous ? (0 = retour) : ", 0, NB_SUSPECTS);
    if (s == 0) return;

    if (accuser(g, s - 1) == 0)
        printf("\nAccusation incorrecte ! Il vous reste %d tentative(s).\n",
               g->accusations_restantes);
}

int main(void)
{
    Game g;
    int quitter = 0;

    printf("=== SUSPICION : THE AI DETECTIVE ===\n\n");
    printf("Richard Montclair a ete retrouve mort dans sa bibliotheque.\n");
    printf("5 suspects : Adam, Sarah, Youssef, Lina, Daniel.\n\n");
    printf("Difficulte :\n  1. Easy\n  2. Medium\n  3. Hard\n");
    int d = lire_entier("Choix : ", 1, 3);

    init_game(&g, (Difficulte)(d - 1), 0);

    while (g.etat == PARTIE_EN_COURS && !quitter) {
        afficher_statut(&g);
        printf("1. Explorer\n2. Interroger\n3. Consulter les indices\n"
               "4. Consulter analyse IA\n5. Accuser\n0. Quitter\n");
        int c = lire_entier("> ", 0, 9);

        switch (c) {
        case 1: menu_explorer(&g);     break;
        case 2: menu_interroger(&g);   break;
        case 3: consulter_indices(&g); break;
        case 4: afficher_analyse(&g);  break;
        case 5: menu_accuser(&g);      break;
        case 9: printf("[DEBUG] coupable = %s (scenario S%d)\n",
                       g.suspects[g.coupable_id].nom, g.scenario + 1); break;
        case 0: quitter = 1;           break;
        default:                       break;
        }
    }

    if (g.etat == PARTIE_VICTOIRE)
        printf("\n*** VICTOIRE ! %s est le coupable. ***\n", g.suspects[g.coupable_id].nom);
    else if (g.etat == PARTIE_DEFAITE)
        printf("\n*** DEFAITE... Le coupable etait %s. ***\n", g.suspects[g.coupable_id].nom);
    else
        printf("\nAu revoir.\n");
    return 0;
}

#endif /* USE_GUI */
