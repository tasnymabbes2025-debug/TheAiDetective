/* ai.c - IA symbolique (Chapitres 3 et 4)
   - base de faits + base de regles SI/ALORS
   - moteur d'inference : chainage avant et chainage arriere
   - arbre de decision (reponses des suspects)
   - suggestion de questions (scoring + tri) */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ai.h"
#include "evidence.h"

/* categorie d'indice -> question a laquelle il se rapporte
   (Empreintes, Lettre, Couteau, Temoin, Bijou, Photo, Telephone, Robe) */
static const int CAT_VERS_QUESTION[NB_CATEGORIES] = {
    Q_EMPREINTES, Q_LETTRE, Q_BRUIT, Q_BRUIT,
    Q_RELATION,   Q_RELATION, Q_LETTRE, Q_EMPREINTES
};

int ai_question_liee(int categorie)
{
    if (categorie < 0 || categorie >= NB_CATEGORIES) return Q_LIEU;
    return CAT_VERS_QUESTION[categorie];
}

/* ====================================================================
   BASE DE FAITS
   ==================================================================== */

int ai_ajouter_fait(BaseFaits *b, TypeFait type, int suspect, int arg,
                    int valeur, OrigineFait origine, int regle)
{
    for (int i = 0; i < b->nb; i++) {
        const Fait *f = &b->faits[i];
        if (f->type == type && f->suspect == suspect &&
            f->arg == arg && f->valeur == valeur)
            return 0;
    }
    if (b->nb >= MAX_FAITS) return 0;
    Fait *n = &b->faits[b->nb++];
    n->type = type; n->suspect = suspect; n->arg = arg;
    n->valeur = valeur; n->origine = origine; n->regle = regle;
    return 1;
}

int ai_fait_existe(const BaseFaits *b, TypeFait type, int suspect, int arg)
{
    for (int i = 0; i < b->nb; i++) {
        const Fait *f = &b->faits[i];
        if (f->type == type && f->suspect == suspect &&
            (arg == ARG_QUELCONQUE || f->arg == arg))
            return 1;
    }
    return 0;
}

void ai_synchroniser_faits(Game *g)
{
    BaseFaits *b = &g->base;
    for (int i = 0; i < NB_INDICES_PARTIE; i++) {
        const Evidence *e = &g->indices[i];
        if (e->decouvert && e->suspect_associe != AUCUN)
            ai_ajouter_fait(b, FAIT_INDICE_DECOUVERT, e->suspect_associe, i, 0,
                            ORIGINE_OBSERVE, 0);
    }
    for (int s = 0; s < NB_SUSPECTS; s++) {
        if (g->alibi_declare[s] != AUCUN)
            ai_ajouter_fait(b, FAIT_ALIBI_DECLARE, s, g->alibi_declare[s], 0,
                            ORIGINE_OBSERVE, 0);
        for (int q = 0; q < NB_QUESTIONS; q++)
            if (g->declaration[s][q] != DECL_AUCUNE)
                ai_ajouter_fait(b, FAIT_DECLARATION, s, q, g->declaration[s][q],
                                ORIGINE_OBSERVE, 0);
    }
}

/* ====================================================================
   BASE DE REGLES  (SI ... ALORS ...)
   ==================================================================== */

/* Lieu atteste par un indice pour le suspect s (ou AUCUN) */
static int lieu_atteste(const Game *g, const Evidence *e, int s)
{
    if (e->type == INDICE_INCRIMINANT) return BIBLIOTHEQUE;
    if (e->type == INDICE_INNOCENTANT) return g->lieu_reel[s];
    return AUCUN;
}

/* R1 : SI un indice "Empreintes" incriminant concerne s ALORS empreintes sur le lieu du crime */
static int r1_empreintes(Game *g)
{
    BaseFaits *b = &g->base; int n = 0;
    for (int k = 0; k < b->nb; k++) {
        Fait f = b->faits[k];
        if (f.type != FAIT_INDICE_DECOUVERT) continue;
        const Evidence *e = &g->indices[f.arg];
        if (e->categorie == 0 && e->type == INDICE_INCRIMINANT)
            n += ai_ajouter_fait(b, FAIT_EMPREINTES_LIEU, f.suspect, f.arg, 0,
                                 ORIGINE_DEDUIT, 1);
    }
    return n;
}

/* R2 : SI s a admis une tension (aveu a la question "relation")
        OU SI une lettre de menace incriminante le concerne ALORS s a un mobile */
static int r2_mobile(Game *g)
{
    BaseFaits *b = &g->base; int n = 0;
    for (int k = 0; k < b->nb; k++) {
        Fait f = b->faits[k];
        if (f.type == FAIT_DECLARATION && f.arg == Q_RELATION && f.valeur == DECL_AVEU)
            n += ai_ajouter_fait(b, FAIT_MOBILE, f.suspect, 0, 0, ORIGINE_DEDUIT, 2);
        if (f.type == FAIT_INDICE_DECOUVERT) {
            const Evidence *e = &g->indices[f.arg];
            if (e->categorie == 1 && e->type == INDICE_INCRIMINANT)
                n += ai_ajouter_fait(b, FAIT_MOBILE, f.suspect, 0, 0, ORIGINE_DEDUIT, 2);
        }
    }
    return n;
}

/* R3 : SI un autre indice incriminant concerne s ALORS indice accablant */
static int r3_accablant(Game *g)
{
    BaseFaits *b = &g->base; int n = 0;
    for (int k = 0; k < b->nb; k++) {
        Fait f = b->faits[k];
        if (f.type != FAIT_INDICE_DECOUVERT) continue;
        const Evidence *e = &g->indices[f.arg];
        if (e->type == INDICE_INCRIMINANT && e->categorie != 0 && e->categorie != 1)
            n += ai_ajouter_fait(b, FAIT_INDICE_ACCABLANT, f.suspect, f.arg, 0,
                                 ORIGINE_DEDUIT, 3);
    }
    return n;
}

/* R4 : SI s declare (ou avoue) avoir ete a la bibliotheque ALORS presence sur le lieu */
static int r4_presence(Game *g)
{
    BaseFaits *b = &g->base; int n = 0;
    for (int k = 0; k < b->nb; k++) {
        Fait f = b->faits[k];
        if (f.type == FAIT_ALIBI_DECLARE && f.arg == BIBLIOTHEQUE)
            n += ai_ajouter_fait(b, FAIT_PRESENCE_LIEU, f.suspect, 0, 0,
                                 ORIGINE_DEDUIT, 4);
    }
    return n;
}

/* R5 : SI s declare un lieu ET un indice atteste un AUTRE lieu ALORS faux alibi */
static int r5_faux_alibi(Game *g)
{
    BaseFaits *b = &g->base; int n = 0;
    for (int a = 0; a < b->nb; a++) {
        Fait fa = b->faits[a];
        if (fa.type != FAIT_ALIBI_DECLARE) continue;
        for (int c = 0; c < b->nb; c++) {
            Fait fc = b->faits[c];
            if (fc.type != FAIT_INDICE_DECOUVERT || fc.suspect != fa.suspect) continue;
            int lieu = lieu_atteste(g, &g->indices[fc.arg], fa.suspect);
            if (lieu != AUCUN && lieu != fa.arg)
                n += ai_ajouter_fait(b, FAIT_FAUX_ALIBI, fa.suspect, fc.arg, lieu,
                                     ORIGINE_DEDUIT, 5);
        }
    }
    return n;
}

/* R6 : SI faux alibi ALORS contradiction (importante si l'indice place s au lieu du crime)
        [regle de profondeur 2 : depend du fait deduit par R5] */
static int r6_contradiction_alibi(Game *g)
{
    BaseFaits *b = &g->base; int n = 0;
    for (int k = 0; k < b->nb; k++) {
        Fait f = b->faits[k];
        if (f.type == FAIT_FAUX_ALIBI)
            n += ai_ajouter_fait(b, FAIT_CONTRADICTION_ALIBI, f.suspect, f.arg,
                                 f.valeur == BIBLIOTHEQUE ? 1 : 0, ORIGINE_DEDUIT, 6);
    }
    return n;
}

/* R7 : SI s a menti sur une question ET un indice qui s'y rapporte le concerne
        ALORS contradiction (importante si l'indice est incriminant) */
static int r7_contradiction_mensonge(Game *g)
{
    BaseFaits *b = &g->base; int n = 0;
    for (int d = 0; d < b->nb; d++) {
        Fait fd = b->faits[d];
        if (fd.type != FAIT_DECLARATION || fd.valeur != DECL_MENSONGE) continue;
        for (int c = 0; c < b->nb; c++) {
            Fait fc = b->faits[c];
            if (fc.type != FAIT_INDICE_DECOUVERT || fc.suspect != fd.suspect) continue;
            const Evidence *e = &g->indices[fc.arg];
            if (ai_question_liee(e->categorie) == fd.arg)
                n += ai_ajouter_fait(b, FAIT_CONTRADICTION_MENSONGE, fd.suspect, fc.arg,
                                     e->type == INDICE_INCRIMINANT ? 1 : 0,
                                     ORIGINE_DEDUIT, 7);
        }
    }
    return n;
}

/* R8 : SI un indice innocentant concerne s ALORS preuve d'innocence */
static int r8_innocence(Game *g)
{
    BaseFaits *b = &g->base; int n = 0;
    for (int k = 0; k < b->nb; k++) {
        Fait f = b->faits[k];
        if (f.type != FAIT_INDICE_DECOUVERT) continue;
        if (g->indices[f.arg].type == INDICE_INNOCENTANT)
            n += ai_ajouter_fait(b, FAIT_INNOCENCE, f.suspect, f.arg, 0,
                                 ORIGINE_DEDUIT, 8);
    }
    return n;
}

typedef struct {
    const char *texte;
    int (*appliquer)(Game *);
} Regle;

static const Regle REGLES[NB_REGLES] = {
    { "R1: SI indice Empreintes incriminant ALORS empreintes sur le lieu du crime (+40)", r1_empreintes },
    { "R2: SI aveu de tension OU lettre de menace incriminante ALORS mobile (+20)",       r2_mobile },
    { "R3: SI autre indice incriminant ALORS indice accablant (+15)",                     r3_accablant },
    { "R4: SI declare etre a la bibliotheque ALORS presence sur le lieu (+15)",           r4_presence },
    { "R5: SI alibi declare ET indice atteste un autre lieu ALORS faux alibi (+30)",      r5_faux_alibi },
    { "R6: SI faux alibi ALORS contradiction (+20 si importante)",                        r6_contradiction_alibi },
    { "R7: SI mensonge ET indice lie a la question ALORS contradiction (+20 si importante)", r7_contradiction_mensonge },
    { "R8: SI indice innocentant ALORS preuve d'innocence (-50)",                         r8_innocence }
};

const char *ai_texte_regle(int index)
{
    if (index < 0 || index >= NB_REGLES) return "?";
    return REGLES[index].texte;
}

/* CHAINAGE AVANT : on applique toutes les regles tant que de nouveaux faits apparaissent */
int ai_inferer(Game *g)
{
    int total = 0, nouveaux;
    do {
        nouveaux = 0;
        for (int r = 0; r < NB_REGLES; r++)
            nouveaux += REGLES[r].appliquer(g);
        total += nouveaux;
    } while (nouveaux > 0);
    return total;
}

/* ====================================================================
   ARBRE DE DECISION (reponses des suspects)
   ==================================================================== */

static int a_un_indice_lie(const Game *g, int s, int q)
{
    for (int i = 0; i < NB_INDICES_PARTIE; i++) {
        const Evidence *e = &g->indices[i];
        if (e->decouvert && e->suspect_associe == s &&
            ai_question_liee(e->categorie) == q)
            return 1;
    }
    return 0;
}

/* Le suspect a-t-il quelque chose a cacher sur cette question ? */
int ai_cache_quelque_chose(const Game *g, int s, int q)
{
    const Suspect *p = &g->suspects[s];
    switch (q) {
    case Q_LIEU:     return p->faux_alibi;
    case Q_RELATION: return p->a_un_mobile &&
                            (p->coupable || p->personnalite == MENTEUR);
    default:         return p->coupable || p->personnalite == MENTEUR;
    }
}

/* Pression a partir de laquelle un suspect qui ment craque */
int ai_seuil_effectif(const Game *g, int s, int q)
{
    int t = g->params.seuil_pression;
    switch (g->suspects[s].personnalite) {
    case NERVEUX:     t -= 1; break;   /* hesite face a la pression */
    case INTELLIGENT: t += 1; break;   /* tient plus longtemps */
    default: break;
    }
    if (a_un_indice_lie(g, s, q)) t -= 1;           /* indice decouvert : il est coince */
    for (int k = 0; k < NB_QUESTIONS; k++)          /* historique : il a deja avoue */
        if (g->declaration[s][k] == DECL_AVEU) { t -= 1; break; }
    return t < 1 ? 1 : t;
}

Declaration ai_decider_declaration(const Game *g, int s, int q)
{
    if (!ai_cache_quelque_chose(g, s, q)) {
        /* rien a cacher : il dit la verite (et admet son mobile s'il en a un) */
        if (q == Q_RELATION && g->suspects[s].a_un_mobile) return DECL_AVEU;
        return DECL_VERITE;
    }
    if (g->suspects[s].pression >= ai_seuil_effectif(g, s, q)) return DECL_AVEU;
    return DECL_MENSONGE;
}

static const char *REPONSES[NB_QUESTIONS][3] = {
    /* Q_LIEU (%s = lieu) */
    { "J'etais %s au moment du crime.",
      "J'etais %s, je vous l'assure.",
      "Bon... en realite, j'etais %s." },
    /* Q_RELATION */
    { "Nous nous entendions bien. Je n'avais aucune raison de lui en vouloir.",
      "C'etait un homme respectable. Il n'y avait rien de special entre nous.",
      "Il y avait des tensions entre nous, je ne vais pas le nier. Il me genait." },
    /* Q_BRUIT */
    { "J'ai entendu un bruit sourd vers la bibliotheque, mais je n'ai pas bouge.",
      "Non, rien du tout. J'etais bien trop loin pour entendre quoi que ce soit.",
      "Si... j'ai entendu une dispute, puis un cri. J'ai eu peur d'en parler." },
    /* Q_LETTRE */
    { "Cette lettre de menace ? Je n'en sais rien, je ne l'ai jamais lue.",
      "Je n'ai jamais vu cette lettre de ma vie.",
      "Je l'ai vue... Je ne voulais pas etre mele a cette histoire." },
    /* Q_EMPREINTES */
    { "Je ne suis pas alle dans la bibliotheque ce soir-la.",
      "Mes empreintes ? Impossible, je n'y ai pas mis les pieds.",
      "Je suis passe a la bibliotheque ce soir-la... mais je n'ai rien fait." }
};

static const char *prefixe(Personnalite p, Declaration d)
{
    if (d == DECL_AVEU) return "(baisse les yeux) ";
    switch (p) {
    case NERVEUX:  return d == DECL_MENSONGE ? "(se mordille la levre) Euh... " : "(hesite) ";
    case CALME:    return "(d'une voix posee) ";
    case MENTEUR:  return "(sourit) ";
    case HONNETE:  return "(regarde droit dans les yeux) ";
    default:       return "(reflechit un instant) ";
    }
}

void ai_repondre(Game *g, int s, int q, char *rep, size_t taille)
{
    Declaration d = ai_decider_declaration(g, s, q);
    int lieu = g->lieu_reel[s];
    g->declaration[s][q] = d;

    if (q == Q_LIEU) {
        if (d == DECL_MENSONGE) lieu = (g->lieu_reel[s] % 4) + 1;   /* faux lieu, jamais la bibliotheque */
        g->alibi_declare[s] = lieu;
    }

    char corps[MAX_TEXTE];
    snprintf(corps, sizeof corps, REPONSES[q][d - 1], lieu_phrase((Piece)lieu));

    const char *suite = "";
    if (d == DECL_MENSONGE && g->suspects[s].personnalite == INTELLIGENT)
        suite = " Et si un indice dit le contraire, il y a forcement une explication.";

    snprintf(rep, taille, "%s : %s\"%s\"%s", g->suspects[s].nom,
             prefixe(g->suspects[s].personnalite, d), corps, suite);
}

void ai_reagir_preuve(Game *g, int s, int i, char *rep, size_t taille)
{
    const Evidence *e = &g->indices[i];
    const char *nom = g->suspects[s].nom;
    Personnalite p = g->suspects[s].personnalite;
    int q = ai_question_liee(e->categorie);

    if (e->suspect_associe != s) {
        snprintf(rep, taille, "%s : \"Cet indice (%s) ? Je ne vois pas le rapport avec moi.\"",
                 nom, e->nom);
        return;
    }

    if (g->declaration[s][q] == DECL_MENSONGE) {
        g->declaration[s][q] = DECL_AVEU;           /* pris en defaut : il craque */
        const char *aveu =
            p == NERVEUX     ? "(pale) Je... d'accord, j'ai menti." :
            p == CALME       ? "(un temps) Vous avez raison. Je n'ai pas tout dit." :
            p == MENTEUR     ? "(grimace) Bon... vous m'avez eu." :
            p == INTELLIGENT ? "(sourire crispe) Bien joue. Je vais etre franc." :
                               "(soupire) Oui, j'ai omis quelque chose.";
        snprintf(rep, taille, "%s : %s\"%s\"  >> Contradiction ! Il avoue.",
                 nom, "", aveu);
        return;
    }

    if (e->type == INDICE_INCRIMINANT) {
        const char *defense =
            p == NERVEUX     ? "(transpire) Ca... ca ne prouve rien du tout !" :
            p == INTELLIGENT ? "Une coincidence. N'importe qui aurait pu faire ca." :
            p == MENTEUR     ? "Ca ? On m'a certainement tendu un piege." :
                               "Ca ne prouve rien.";
        snprintf(rep, taille, "%s : \"%s\"", nom, defense);
    } else if (e->type == INDICE_INNOCENTANT) {
        snprintf(rep, taille, "%s : \"Voila qui prouve ma bonne foi, non ?\"", nom);
    } else {
        snprintf(rep, taille, "%s : \"Oui, c'est a moi. Et alors ?\"", nom);
    }
}

/* ====================================================================
   CHAINAGE ARRIERE : but "s est coupable"
   ==================================================================== */

#define AJOUT_VERIF(t, su, a, ...) do { if (n < max) { \
    out[n].type = (t); out[n].suspect = (su); out[n].arg = (a); \
    snprintf(out[n].texte, MAX_TEXTE, __VA_ARGS__); n++; } } while (0)

int ai_chainage_arriere(const Game *g, int s, Verification out[], int max)
{
    const BaseFaits *b = &g->base;
    const char *nom = g->suspects[s].nom;
    int n = 0;

    /* Sous-but 1 : MOBILE(s) */
    if (!ai_fait_existe(b, FAIT_MOBILE, s, ARG_QUELCONQUE)) {
        if (!g->historique[s][Q_RELATION])
            AJOUT_VERIF(VERIF_QUESTION, s, Q_RELATION,
                        "Mobile de %s : lui demander \"%.120s\"", nom, g->questions[Q_RELATION].texte);
        else
            AJOUT_VERIF(VERIF_INDICE, s, AUCUN,
                        "Mobile de %s : il le cache peut-etre. Cherchez une lettre, une photo ou un bijou.", nom);
    }

    /* Sous-but 2 : PRESENCE sur le lieu du crime */
    if (!ai_fait_existe(b, FAIT_EMPREINTES_LIEU, s, ARG_QUELCONQUE) &&
        !ai_fait_existe(b, FAIT_INDICE_ACCABLANT, s, ARG_QUELCONQUE) &&
        !ai_fait_existe(b, FAIT_PRESENCE_LIEU, s, ARG_QUELCONQUE)) {
        int u = AUCUN;
        for (int i = 0; i < NB_INDICES_PARTIE && u == AUCUN; i++)
            if (!g->indices[i].decouvert) u = i;
        if (u != AUCUN) {
            if (g->params.aide_ia == AIDE_FORTE)
                AJOUT_VERIF(VERIF_INDICE, s, u,
                            "Presence de %s sur les lieux : il reste des indices a trouver (piste : %s).",
                            nom, nom_piece(g->indices[u].piece));
            else
                AJOUT_VERIF(VERIF_INDICE, s, u,
                            "Presence de %s sur les lieux : il reste des indices a trouver.", nom);
        } else {
            AJOUT_VERIF(VERIF_INDICE, s, AUCUN,
                        "Aucun indice materiel ne place %s sur les lieux.", nom);
        }
    }

    /* Sous-but 3 : FAUX_ALIBI(s) */
    /* satisfait par un faux alibi demasque OU par un aveu de presence */
    if (!ai_fait_existe(b, FAIT_FAUX_ALIBI, s, ARG_QUELCONQUE) &&
        !ai_fait_existe(b, FAIT_PRESENCE_LIEU, s, ARG_QUELCONQUE)) {
        if (!g->historique[s][Q_LIEU])
            AJOUT_VERIF(VERIF_QUESTION, s, Q_LIEU,
                        "Alibi de %s : lui demander \"%.120s\"", nom, g->questions[Q_LIEU].texte);
        else
            AJOUT_VERIF(VERIF_INDICE, s, AUCUN,
                        "Alibi de %s : trouver un indice qui atteste ou il etait vraiment.", nom);
        for (int i = 0; i < NB_INDICES_PARTIE; i++) {
            const Evidence *e = &g->indices[i];
            if (e->decouvert && e->suspect_associe == s && !g->preuves_presentees[s][i])
                AJOUT_VERIF(VERIF_PREUVE, s, i,
                            "Presenter l'indice \"%s\" a %s pour tester sa reaction.", e->nom, nom);
        }
    }
    return n;
}

/* ====================================================================
   SUGGESTION DE QUESTIONS : scoring de pertinence + tri
   ==================================================================== */

static int cmp_suggestion(const void *a, const void *b)
{
    const Suggestion *x = a, *y = b;
    if (y->score != x->score)       return y->score - x->score;
    if (x->suspect != y->suspect)   return x->suspect - y->suspect;
    return x->arg - y->arg;
}

int ai_suggerer(const Game *g, const int scores[NB_SUSPECTS],
                Suggestion out[], int max)
{
    Suggestion tmp[NB_SUSPECTS * NB_QUESTIONS + NB_SUSPECTS * NB_INDICES_PARTIE];
    int n = 0;
    if (g->questions_restantes <= 0) return 0;

    for (int s = 0; s < NB_SUSPECTS; s++) {
        for (int q = 0; q < NB_QUESTIONS; q++) {
            if (g->historique[s][q]) continue;
            int sc = 20 + scores[s] / 4;
            if (q == Q_LIEU && g->alibi_declare[s] == AUCUN)                        sc += 30;
            if (q == Q_RELATION &&
                !ai_fait_existe(&g->base, FAIT_MOBILE, s, ARG_QUELCONQUE))          sc += 20;
            if (a_un_indice_lie(g, s, q))                                           sc += 25;
            if (g->suspects[s].pression + 1 >= g->params.seuil_pression)            sc += 10;
            Suggestion *t = &tmp[n++];
            t->est_preuve = 0; t->suspect = s; t->arg = q; t->score = sc;
            snprintf(t->texte, MAX_TEXTE, "Demander a %s : %.200s",
                     g->suspects[s].nom, g->questions[q].texte);
        }
    }
    for (int i = 0; i < NB_INDICES_PARTIE; i++) {
        const Evidence *e = &g->indices[i];
        int s = e->suspect_associe;
        if (!e->decouvert || s == AUCUN || g->preuves_presentees[s][i]) continue;
        int sc = 40 + scores[s] / 4;
        if (g->declaration[s][ai_question_liee(e->categorie)] == DECL_MENSONGE) sc += 35;
        Suggestion *t = &tmp[n++];
        t->est_preuve = 1; t->suspect = s; t->arg = i; t->score = sc;
        snprintf(t->texte, MAX_TEXTE, "Presenter \"%s\" a %s", e->nom, g->suspects[s].nom);
    }

    qsort(tmp, (size_t)n, sizeof tmp[0], cmp_suggestion);
    int m = n < max ? n : max;
    for (int i = 0; i < m; i++) out[i] = tmp[i];
    return m;
}
