/* game.c - initialisation de la partie
   Textes en ASCII (sans accents) : console Windows et police par defaut de Raylib. */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "game.h"
#include "evidence.h"

static const char *NOMS[NB_SUSPECTS] =
    { "Adam", "Sarah", "Youssef", "Lina", "Daniel" };

static const char *ROLES[NB_SUSPECTS] =
    { "Associe professionnel", "Epouse", "Neveu",
      "Employee du manoir", "Ancien ami" };

static const Personnalite PERSOS[NB_SUSPECTS] =
    { NERVEUX, CALME, MENTEUR, HONNETE, INTELLIGENT };

/* 8 categories = les 8 icones de la maquette */
static const char *NOMS_INDICES[NB_CATEGORIES] = {
    "Empreintes", "Lettre", "Couteau", "Temoin",
    "Bijou", "Photo", "Telephone", "Robe"
};

/* Variante 0 : pointe vers le COUPABLE (1 x %s = nom) */
static const char *DESC_VRAI[NB_CATEGORIES] = {
    "Des empreintes de %s sont relevees sur le fauteuil, pres du corps.",
    "Une lettre de menace, ecriture tres proche de celle de %s.",
    "Un couteau retrouve pres du corps porte les initiales de %s.",
    "Un temoin affirme avoir vu %s pres de la bibliotheque au moment du crime.",
    "Un bijou arrache, retrouve pres du corps, appartient a %s.",
    "Une photo montre %s menacant la victime quelques jours avant.",
    "Un message sur le telephone de la victime est signe de %s : \"Il faut qu'on parle ce soir.\"",
    "Un morceau de tissu accroche a la porte de la bibliotheque vient de la robe de %s."
};

/* Variante 1 : AUTRE suspect (%s nom, %s lieu).
   Categories paires -> INNOCENTANT (prouve ou il etait) ; impaires -> NEUTRE. */
static const char *DESC_FAUX[NB_CATEGORIES] = {
    "Des empreintes de %s ont ete relevees %s : il y etait au moment du crime.",
    "Un brouillon de lettre chez %s : simple jeu d'ecriture, sans lien avec le crime.",
    "Un couteau propre, range par %s : il se trouvait %s au moment du crime.",
    "Un temoin a croise %s dans le jardin plus tard, sans lien avec le crime.",
    "Un bijou de %s retrouve %s : preuve qu'il y etait au moment du crime.",
    "Une photo de famille ou %s apparait, sans lien avec le crime.",
    "Le telephone de %s a borne %s au moment du crime.",
    "Une robe tachee de vin appartient a %s : tache du diner, sans lien avec le crime."
};

static const char *TEXTES_QUESTIONS[NB_QUESTIONS] = {
    "Ou etiez-vous au moment du crime ?",
    "Quelle etait votre relation avec la victime ?",
    "Avez-vous entendu un bruit suspect ?",
    "Que savez-vous de la lettre de menace ?",
    "Pourquoi vos empreintes seraient-elles dans la bibliotheque ?"
};

const char *nom_difficulte(Difficulte d)
{
    switch (d) {
    case EASY:   return "Easy";
    case MEDIUM: return "Medium";
    default:     return "Hard";
    }
}

void params_difficulte(Difficulte d, ParamsDifficulte *p)
{
    switch (d) {
    case EASY:
        p->max_questions = 20; p->max_accusations = 3; p->seuil_pression = 2;
        p->aide_ia = AIDE_FORTE;   p->score_visible = 1;
        break;
    case MEDIUM:
        p->max_questions = 14; p->max_accusations = 2; p->seuil_pression = 3;
        p->aide_ia = AIDE_MOYENNE; p->score_visible = 1;
        break;
    default:
        p->max_questions = 10; p->max_accusations = 1; p->seuil_pression = 4;
        p->aide_ia = AIDE_FAIBLE;  p->score_visible = 0;
        break;
    }
}

static void melanger(int *t, int n)           /* Fisher-Yates */
{
    for (int i = n - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int tmp = t[i]; t[i] = t[j]; t[j] = tmp;
    }
}

static void init_suspects(Game *g)
{
    int c = g->coupable_id;
    for (int i = 0; i < NB_SUSPECTS; i++) {
        Suspect *s = &g->suspects[i];
        s->id = i;
        snprintf(s->nom,  MAX_NOM, "%s", NOMS[i]);
        snprintf(s->role, MAX_NOM, "%s", ROLES[i]);
        s->personnalite    = PERSOS[i];
        s->coupable        = (i == c);
        s->a_un_mobile     = (i == c) || (g->difficulte == HARD)
                             || (((i + g->scenario) % 2) == 0);
        s->faux_alibi      = (i == c) || (i == (c + 1) % NB_SUSPECTS);
        s->pression        = 0;
        s->score_suspicion = 0;
        /* le coupable etait a la bibliotheque, les autres ailleurs */
        g->lieu_reel[i]    = (i == c) ? BIBLIOTHEQUE : 1 + ((i + g->scenario) % 4);
        g->alibi_declare[i] = AUCUN;
    }
}

static void init_questions(Game *g)
{
    for (int q = 0; q < NB_QUESTIONS; q++) {
        g->questions[q].id   = q;
        g->questions[q].type = (TypeQuestion)q;
        snprintf(g->questions[q].texte, MAX_TEXTE, "%s", TEXTES_QUESTIONS[q]);
    }
}

/* Pool de 16 : pool[2k] = vrai (coupable), pool[2k+1] = faux (autre suspect) */
static void construire_pool(const Game *g, Evidence pool[TAILLE_POOL])
{
    int c = g->coupable_id;
    for (int k = 0; k < NB_CATEGORIES; k++) {
        int autre = (c + 1 + k / 2) % NB_SUSPECTS;   /* toujours != c */
        for (int v = 0; v < 2; v++) {
            Evidence *e = &pool[2 * k + v];
            e->id        = 2 * k + v;
            e->categorie = k;
            snprintf(e->nom, MAX_NOM, "%s", NOMS_INDICES[k]);
            e->piece     = (Piece)((k + 2 * v + g->scenario) % NB_PIECES);
            e->decouvert = 0;
            e->prerequis = AUCUN;
            if (v == 0) {
                e->type = INDICE_INCRIMINANT;
                e->suspect_associe = c;
                snprintf(e->description, MAX_TEXTE, DESC_VRAI[k], NOMS[c]);
            } else {
                e->type = (k % 2 == 0) ? INDICE_INNOCENTANT : INDICE_NEUTRE;
                e->suspect_associe = autre;
                snprintf(e->description, MAX_TEXTE, DESC_FAUX[k], NOMS[autre],
                         lieu_phrase((Piece)g->lieu_reel[autre]));
            }
        }
    }
}

/* Tire 8 indices : 1 par categorie ; Easy 5 incriminants / Medium 4 / Hard 3 ;
   au moins 1 innocentant ; Hard : ordre impose (prerequis). */
static void tirer_indices(Game *g)
{
    Evidence pool[TAILLE_POOL];
    int variante[NB_CATEGORIES] = {0};
    int nb_vrais = (g->difficulte == EASY) ? 5 : (g->difficulte == MEDIUM) ? 4 : 3;
    int nb_faux  = NB_CATEGORIES - nb_vrais;

    construire_pool(g, pool);

    variante[2 * (rand() % 4)] = 1;      /* 1 innocentant garanti */
    nb_faux--;
    while (nb_faux > 0) {
        int k = rand() % NB_CATEGORIES;
        if (variante[k] == 0) { variante[k] = 1; nb_faux--; }
    }

    int ordre[NB_INDICES_PARTIE];
    for (int k = 0; k < NB_INDICES_PARTIE; k++) ordre[k] = k;
    melanger(ordre, NB_INDICES_PARTIE);

    for (int i = 0; i < NB_INDICES_PARTIE; i++) {
        int k = ordre[i];
        g->indices[i]    = pool[2 * k + variante[k]];
        g->indices[i].id = i;
    }

    if (g->difficulte == HARD) {
        g->indices[1].prerequis = 0;
        g->indices[3].prerequis = 2;
        g->indices[5].prerequis = 4;
    }
}

void init_game(Game *g, Difficulte d, unsigned int graine)
{
    for (size_t i = 0; i < sizeof *g; i++) ((unsigned char *)g)[i] = 0;

    srand(graine ? graine : (unsigned int)time(NULL));

    g->difficulte = d;
    params_difficulte(d, &g->params);

    g->scenario    = rand() % NB_SCENARIOS;
    g->coupable_id = g->scenario;

    init_suspects(g);
    init_questions(g);
    tirer_indices(g);

    g->piece_courante         = BIBLIOTHEQUE;
    g->questions_posees       = 0;
    g->questions_restantes    = g->params.max_questions;
    g->accusations_restantes  = g->params.max_accusations;
    g->base.nb                = 0;
    g->etat                   = PARTIE_EN_COURS;
}

int accuser(Game *g, int s)
{
    if (s < 0 || s >= NB_SUSPECTS || g->etat != PARTIE_EN_COURS) return -1;
    if (s == g->coupable_id) {
        g->etat = PARTIE_VICTOIRE;
        return 1;
    }
    g->accusations_restantes--;
    if (g->accusations_restantes <= 0) g->etat = PARTIE_DEFAITE;
    return 0;
}
