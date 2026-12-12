/* tests.c - harnais de tests console (T01..T12 + 2 bonus)
   Compiler avec les modules SANS main.c :
   gcc -Wall -Wextra -std=c11 tests.c game.c evidence.c interrogation.c ai.c investigation.c -o tests
   Les tests ne dependent pas d'un resultat precis de rand() (portables). */

#include <stdio.h>
#include <string.h>
#include "structures.h"
#include "game.h"
#include "evidence.h"
#include "interrogation.h"
#include "ai.h"
#include "investigation.h"

static int echecs = 0;
static int total  = 0;

#define CHECK(cond) do { total++; if (!(cond)) { echecs++; \
    printf("    ECHEC ligne %d : %s\n", __LINE__, #cond); } } while (0)

static void titre(const char *t) { printf("[%s]\n", t); }

/* ---------- utilitaires ---------- */
static void tout_decouvrir(Game *g)
{
    for (int i = 0; i < NB_INDICES_PARTIE; i++) g->indices[i].decouvert = 1;
}

static int trouver_indice_type(const Game *g, TypeIndice t)
{
    for (int i = 0; i < NB_INDICES_PARTIE; i++)
        if (g->indices[i].type == t) return i;
    return -1;
}

/* ================= T01 : lancement ================= */
static void t01(void)
{
    titre("T01 Lancement / parametres de difficulte");
    Game g;
    init_game(&g, EASY, 1);
    CHECK(g.params.max_questions == 20 && g.params.max_accusations == 3 &&
          g.params.seuil_pression == 2 && g.params.aide_ia == AIDE_FORTE &&
          g.params.score_visible == 1);
    init_game(&g, MEDIUM, 1);
    CHECK(g.params.max_questions == 14 && g.params.max_accusations == 2 &&
          g.params.seuil_pression == 3 && g.params.aide_ia == AIDE_MOYENNE &&
          g.params.score_visible == 1);
    init_game(&g, HARD, 1);
    CHECK(g.params.max_questions == 10 && g.params.max_accusations == 1 &&
          g.params.seuil_pression == 4 && g.params.aide_ia == AIDE_FAIBLE &&
          g.params.score_visible == 0);
    CHECK(g.etat == PARTIE_EN_COURS);
}

/* ================= T02 : debut de partie ================= */
static void t02(void)
{
    titre("T02 Debut de partie (scenario, coupable, 8 indices, compteurs a 0)");
    int vu[NB_SCENARIOS] = {0};
    for (unsigned graine = 1; graine <= 150; graine++) {
        for (int d = EASY; d <= HARD; d++) {
            Game g;
            init_game(&g, (Difficulte)d, graine);
            vu[g.scenario] = 1;

            int nb_coup = 0, nb_incr = 0, nb_innoc = 0, cats = 0;
            for (int s = 0; s < NB_SUSPECTS; s++) {
                nb_coup += g.suspects[s].coupable;
                CHECK(g.suspects[s].score_suspicion == 0);
                CHECK(g.suspects[s].pression == 0);
                CHECK(g.alibi_declare[s] == AUCUN);
            }
            CHECK(nb_coup == 1);
            CHECK(g.suspects[g.coupable_id].coupable == 1);
            CHECK(g.lieu_reel[g.coupable_id] == BIBLIOTHEQUE);

            for (int i = 0; i < NB_INDICES_PARTIE; i++) {
                const Evidence *e = &g.indices[i];
                CHECK(e->decouvert == 0);
                cats |= 1 << e->categorie;
                if (e->type == INDICE_INCRIMINANT) {
                    nb_incr++;
                    CHECK(e->suspect_associe == g.coupable_id);
                } else {
                    CHECK(e->suspect_associe != g.coupable_id);
                }
                if (e->type == INDICE_INNOCENTANT) nb_innoc++;
            }
            CHECK(cats == 0xFF);                       /* 1 indice de chaque categorie */
            CHECK(nb_innoc >= 1);                      /* au moins une preuve d'innocence */
            CHECK(nb_incr == (d == EASY ? 5 : d == MEDIUM ? 4 : 3));
            CHECK(g.questions_posees == 0);
            CHECK(g.questions_restantes == g.params.max_questions);
            CHECK(g.base.nb == 0);
        }
    }
    int tous = 1;
    for (int s = 0; s < NB_SCENARIOS; s++) if (!vu[s]) tous = 0;
    CHECK(tous);                                       /* S1..S5 tous possibles */
}

/* ================= T03 : selection de piece ================= */
static void t03(void)
{
    titre("T03 Selection de piece");
    Game g;
    init_game(&g, EASY, 7);
    Piece p = g.indices[0].piece;
    int attendus = 0;
    for (int i = 0; i < NB_INDICES_PARTIE; i++) if (g.indices[i].piece == p) attendus++;
    int n = visiter_piece(&g, p);
    CHECK(g.piece_courante == p);
    CHECK(n == attendus);                              /* Easy : apparition automatique */
    CHECK(g.indices[0].decouvert == 1);

    init_game(&g, MEDIUM, 7);
    n = visiter_piece(&g, g.indices[0].piece);
    CHECK(n == 0);                                     /* Medium : rien d'automatique */
    CHECK(nb_indices_decouverts(&g) == 0);
}

/* ================= T04 : decouverte d'indice ================= */
static void t04(void)
{
    titre("T04 Decouverte d'indice (une seule fois, piece, prerequis)");
    Game g;
    init_game(&g, MEDIUM, 3);
    Evidence *e = &g.indices[0];
    CHECK(collecter_indice(&g, 99) == -1);
    visiter_piece(&g, (Piece)((e->piece + 1) % NB_PIECES));
    CHECK(collecter_indice(&g, 0) == -2);              /* mauvaise piece */
    visiter_piece(&g, e->piece);
    CHECK(collecter_indice(&g, 0) == 0);
    CHECK(e->decouvert == 1);
    CHECK(collecter_indice(&g, 0) == -3);              /* pas deux fois */

    init_game(&g, HARD, 3);
    CHECK(g.indices[1].prerequis == 0);
    visiter_piece(&g, g.indices[1].piece);
    CHECK(collecter_indice(&g, 1) == -4);              /* prerequis manquant */
    g.indices[0].decouvert = 1;
    CHECK(collecter_indice(&g, 1) == 0);
}

/* ================= T05 : interrogatoire ================= */
static void t05(void)
{
    titre("T05 Interrogatoire (quota, cle (suspect,question), pression)");
    Game g; char rep[512];
    init_game(&g, MEDIUM, 5);
    CHECK(interroger(&g, 0, Q_LIEU, rep, sizeof rep) == 0);
    CHECK(g.questions_restantes == 13);
    CHECK(g.questions_posees == 1);
    CHECK(g.suspects[0].pression == 1);
    CHECK(g.historique[0][Q_LIEU] == 1);
    CHECK(strlen(rep) > 0);

    CHECK(interroger(&g, 0, Q_LIEU, rep, sizeof rep) == -3);   /* meme (s,q) */
    CHECK(g.questions_restantes == 13);                        /* ne compte pas */
    CHECK(g.suspects[0].pression == 1);

    CHECK(interroger(&g, 0, Q_RELATION, rep, sizeof rep) == 0); /* autre question */
    CHECK(interroger(&g, 1, Q_LIEU, rep, sizeof rep) == 0);     /* autre suspect */
    CHECK(g.questions_restantes == 11);

    init_game(&g, HARD, 5);                                     /* quota 10 */
    int ok = 0;
    for (int s = 0; s < NB_SUSPECTS; s++)
        for (int q = 0; q < NB_QUESTIONS; q++)
            if (interroger(&g, s, q, rep, sizeof rep) == 0) ok++;
    CHECK(ok == 10);
    CHECK(g.questions_restantes == 0);
    CHECK(interroger(&g, 4, 4, rep, sizeof rep) == -2 ||
          g.historique[4][4] == 1);                             /* bloque ou deja pose */
}

/* ================= T05b : arbre de decision ================= */
static void t05b(void)
{
    titre("T05b Arbre de decision (personnalite, culpabilite, pression)");
    Game g;
    init_game(&g, MEDIUM, 11);
    int c = g.coupable_id;

    g.suspects[c].pression = 0;
    CHECK(ai_decider_declaration(&g, c, Q_EMPREINTES) == DECL_MENSONGE);
    g.suspects[c].pression = ai_seuil_effectif(&g, c, Q_EMPREINTES);
    CHECK(ai_decider_declaration(&g, c, Q_EMPREINTES) == DECL_AVEU);   /* craque */

    /* un suspect honnete, sans mobile cache ni faux alibi : dit la verite */
    int h = -1;
    for (int s = 0; s < NB_SUSPECTS; s++)
        if (!g.suspects[s].coupable && g.suspects[s].personnalite != MENTEUR &&
            !g.suspects[s].faux_alibi) { h = s; break; }
    CHECK(h >= 0);
    if (h >= 0) {
        g.suspects[h].pression = 0;
        CHECK(ai_decider_declaration(&g, h, Q_EMPREINTES) == DECL_VERITE);
    }

    /* seuil selon la personnalite */
    init_game(&g, MEDIUM, 11);
    CHECK(ai_seuil_effectif(&g, 0, Q_LIEU) == g.params.seuil_pression - 1);  /* Adam nerveux */
    CHECK(ai_seuil_effectif(&g, 4, Q_LIEU) == g.params.seuil_pression + 1);  /* Daniel intelligent */
}

/* ================= T06 : presentation de preuve ================= */
static void t06(void)
{
    titre("T06 Presentation de preuve");
    Game g; char rep[512];
    init_game(&g, MEDIUM, 21);
    CHECK(presenter_preuve(&g, 0, 0, rep, sizeof rep) == -4);   /* pas decouvert */
    g.indices[0].decouvert = 1;
    int avant = g.questions_restantes;
    CHECK(presenter_preuve(&g, 0, 0, rep, sizeof rep) == 0);
    CHECK(g.questions_restantes == avant - 1);
    CHECK(g.suspects[0].pression == 1);
    CHECK(presenter_preuve(&g, 0, 0, rep, sizeof rep) == -3);   /* deja presentee */

    /* un menteur confronte a un indice incriminant craque */
    init_game(&g, MEDIUM, 21);
    int c = g.coupable_id;
    int i = trouver_indice_type(&g, INDICE_INCRIMINANT);
    int q = ai_question_liee(g.indices[i].categorie);
    CHECK(interroger(&g, c, q, rep, sizeof rep) == 0);
    CHECK(g.declaration[c][q] == DECL_MENSONGE);
    g.indices[i].decouvert = 1;
    CHECK(presenter_preuve(&g, c, i, rep, sizeof rep) == 0);
    CHECK(g.declaration[c][q] == DECL_AVEU);
}

/* ================= T07 : detection de contradiction ================= */
static void t07(void)
{
    titre("T07 Detection de contradiction (chainage avant)");
    Game g; Analyse a; char rep[512];
    init_game(&g, MEDIUM, 31);
    int c = g.coupable_id;

    CHECK(interroger(&g, c, Q_LIEU, rep, sizeof rep) == 0);
    CHECK(g.declaration[c][Q_LIEU] == DECL_MENSONGE);
    CHECK(g.alibi_declare[c] != g.lieu_reel[c]);

    investigation_analyser(&g, &a);
    CHECK(!ai_fait_existe(&g.base, FAIT_FAUX_ALIBI, c, ARG_QUELCONQUE));  /* pas encore d'indice */

    tout_decouvrir(&g);
    investigation_analyser(&g, &a);
    CHECK(ai_fait_existe(&g.base, FAIT_FAUX_ALIBI, c, ARG_QUELCONQUE));
    CHECK(ai_fait_existe(&g.base, FAIT_CONTRADICTION_ALIBI, c, ARG_QUELCONQUE));
    int grave = 0;
    for (int k = 0; k < a.nb_contradictions; k++)
        if (a.contradictions[k].suspect == c && a.contradictions[k].grave) grave = 1;
    CHECK(grave);
    /* aucun innocent n'est accuse d'une contradiction importante */
    for (int k = 0; k < a.nb_contradictions; k++)
        if (a.contradictions[k].grave) CHECK(a.contradictions[k].suspect == c);
}

/* ================= T08 : calcul des scores ================= */
static void t08(void)
{
    titre("T08 Calcul des scores (bornes [0,100])");
    CHECK(borner_score(150) == 100);
    CHECK(borner_score(-30) == 0);
    CHECK(borner_score(57)  == 57);

    Game g; Analyse a; char rep[512];
    init_game(&g, MEDIUM, 31);
    int c = g.coupable_id;
    investigation_analyser(&g, &a);
    for (int s = 0; s < NB_SUSPECTS; s++) CHECK(a.scores[s] == 0);   /* debut : tout a 0 */

    interroger(&g, c, Q_LIEU, rep, sizeof rep);
    tout_decouvrir(&g);
    investigation_analyser(&g, &a);
    for (int s = 0; s < NB_SUSPECTS; s++)
        CHECK(a.scores[s] >= 0 && a.scores[s] <= 100);
    CHECK(a.scores[c] >= PTS_FAUX_ALIBI + PTS_CONTRADICTION);        /* au moins 50 */
    CHECK(g.suspects[c].score_suspicion == a.scores[c]);

    /* preuve d'innocence : -50 */
    int i = trouver_indice_type(&g, INDICE_INNOCENTANT);
    int s = g.indices[i].suspect_associe;
    CHECK(ai_fait_existe(&g.base, FAIT_INNOCENCE, s, ARG_QUELCONQUE));
    CHECK(a.scores[s] == 0);                                         /* clamp a 0 */
}

/* ================= T09 : classement ================= */
static void t09(void)
{
    titre("T09 Classement des suspects");
    Game g; Analyse a; char rep[512];
    init_game(&g, EASY, 41);
    int c = g.coupable_id;
    interroger(&g, c, Q_LIEU, rep, sizeof rep);
    tout_decouvrir(&g);
    investigation_analyser(&g, &a);

    int vu[NB_SUSPECTS] = {0};
    for (int r = 0; r < NB_SUSPECTS; r++) vu[a.rang[r]]++;
    for (int s = 0; s < NB_SUSPECTS; s++) CHECK(vu[s] == 1);         /* permutation */
    for (int r = 0; r + 1 < NB_SUSPECTS; r++)
        CHECK(a.scores[a.rang[r]] >= a.scores[a.rang[r + 1]]);        /* decroissant */
    CHECK(a.rang[0] == c);                                            /* le coupable en tete */
    CHECK(strstr(a.conclusion, g.suspects[c].nom) != NULL);
}

/* ================= T10 : accusation juste ================= */
static void t10(void)
{
    titre("T10 Accusation juste");
    Game g;
    init_game(&g, EASY, 51);
    CHECK(accuser(&g, g.coupable_id) == 1);
    CHECK(g.etat == PARTIE_VICTOIRE);
    CHECK(accuser(&g, 0) == -1);                                      /* partie terminee */
}

/* ================= T11 : accusation fausse ================= */
static void t11(void)
{
    titre("T11 Accusation fausse");
    Game g;
    init_game(&g, MEDIUM, 61);
    int faux = (g.coupable_id + 1) % NB_SUSPECTS;
    CHECK(accuser(&g, faux) == 0);
    CHECK(g.accusations_restantes == 1);
    CHECK(g.etat == PARTIE_EN_COURS);
    CHECK(accuser(&g, faux) == 0);
    CHECK(g.accusations_restantes == 0);
    CHECK(g.etat == PARTIE_DEFAITE);

    init_game(&g, HARD, 61);                                          /* 1 seule tentative */
    CHECK(accuser(&g, (g.coupable_id + 2) % NB_SUSPECTS) == 0);
    CHECK(g.etat == PARTIE_DEFAITE);
    CHECK(accuser(&g, 99) == -1);
}

/* ================= T12 : recommencer ================= */
static void t12(void)
{
    titre("T12 Recommencer (reinitialisation complete)");
    Game g, h; char rep[512];
    init_game(&g, MEDIUM, 71);
    interroger(&g, 0, Q_LIEU, rep, sizeof rep);
    tout_decouvrir(&g);
    Analyse a; investigation_analyser(&g, &a);
    accuser(&g, g.coupable_id);
    CHECK(g.etat == PARTIE_VICTOIRE);

    init_game(&g, HARD, 72);                                          /* nouvelle partie */
    CHECK(g.etat == PARTIE_EN_COURS);
    CHECK(g.questions_posees == 0);
    CHECK(g.base.nb == 0);
    CHECK(nb_indices_decouverts(&g) == 0);
    int propre = 1;
    for (int s = 0; s < NB_SUSPECTS; s++) {
        if (g.suspects[s].pression != 0 || g.suspects[s].score_suspicion != 0) propre = 0;
        for (int q = 0; q < NB_QUESTIONS; q++)
            if (g.historique[s][q] || g.declaration[s][q]) propre = 0;
    }
    CHECK(propre);

    init_game(&g, MEDIUM, 99);                                        /* meme graine = meme partie */
    init_game(&h, MEDIUM, 99);
    CHECK(g.scenario == h.scenario);
    for (int i = 0; i < NB_INDICES_PARTIE; i++)
        CHECK(strcmp(g.indices[i].description, h.indices[i].description) == 0);
}

/* ================= T13 : chainage arriere (bonus) ================= */
static void t13(void)
{
    titre("T13 Chainage arriere");
    Game g; Analyse a; char rep[512]; Verification v[MAX_VERIFS];
    init_game(&g, EASY, 81);
    int c = g.coupable_id;
    investigation_analyser(&g, &a);
    int avant = ai_chainage_arriere(&g, c, v, MAX_VERIFS);
    CHECK(avant >= 3);                                  /* mobile, presence, alibi a etablir */

    interroger(&g, c, Q_LIEU, rep, sizeof rep);
    interroger(&g, c, Q_RELATION, rep, sizeof rep);
    tout_decouvrir(&g);
    investigation_analyser(&g, &a);
    int apres = ai_chainage_arriere(&g, c, v, MAX_VERIFS);
    CHECK(apres < avant);                               /* les sous-buts se referment */
}

/* ================= T14 : suggestions (bonus) ================= */
static void t14(void)
{
    titre("T14 Suggestion de questions (tri decroissant, pas de doublon)");
    Game g; Analyse a; char rep[512];
    init_game(&g, EASY, 91);
    interroger(&g, 2, Q_LIEU, rep, sizeof rep);
    investigation_analyser(&g, &a);
    CHECK(a.nb_suggestions == 5);                       /* aide forte */
    for (int i = 0; i + 1 < a.nb_suggestions; i++)
        CHECK(a.suggestions[i].score >= a.suggestions[i + 1].score);
    for (int i = 0; i < a.nb_suggestions; i++)
        if (!a.suggestions[i].est_preuve)
            CHECK(!(a.suggestions[i].suspect == 2 && a.suggestions[i].arg == Q_LIEU));
    init_game(&g, HARD, 91);
    investigation_analyser(&g, &a);
    CHECK(a.nb_suggestions == 1);                       /* aide faible */
}

int main(void)
{
    printf("=== TESTS SUSPICION - THE AI DETECTIVE ===\n\n");
    t01(); t02(); t03(); t04(); t05(); t05b(); t06();
    t07(); t08(); t09(); t10(); t11(); t12(); t13(); t14();
    printf("\n%d verifications, %d echec(s).\n", total, echecs);
    printf(echecs == 0 ? "TOUS LES TESTS PASSENT.\n" : "CERTAINS TESTS ECHOUENT.\n");
    return echecs == 0 ? 0 : 1;
}
