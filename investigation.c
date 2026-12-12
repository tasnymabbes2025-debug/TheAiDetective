/* investigation.c - detection des contradictions, scoring borne, classement */

#include <stdio.h>
#include <stdlib.h>
#include "investigation.h"
#include "evidence.h"

int borner_score(int v)
{
    if (v < 0)   return 0;
    if (v > 100) return 100;
    return v;
}

static int contradiction_grave(const BaseFaits *b, int s)
{
    for (int i = 0; i < b->nb; i++) {
        const Fait *f = &b->faits[i];
        if ((f->type == FAIT_CONTRADICTION_ALIBI ||
             f->type == FAIT_CONTRADICTION_MENSONGE) &&
            f->suspect == s && f->valeur == 1)
            return 1;
    }
    return 0;
}

int calculer_score(const Game *g, int s)
{
    const BaseFaits *b = &g->base;
    int v = 0;
    if (ai_fait_existe(b, FAIT_EMPREINTES_LIEU, s, ARG_QUELCONQUE)) v += PTS_EMPREINTES;
    if (ai_fait_existe(b, FAIT_MOBILE,          s, ARG_QUELCONQUE)) v += PTS_MOBILE;
    if (ai_fait_existe(b, FAIT_FAUX_ALIBI,      s, ARG_QUELCONQUE)) v += PTS_FAUX_ALIBI;
    if (contradiction_grave(b, s))                                  v += PTS_CONTRADICTION;
    if (ai_fait_existe(b, FAIT_INDICE_ACCABLANT, s, ARG_QUELCONQUE)) v += PTS_ACCABLANT;
    if (ai_fait_existe(b, FAIT_PRESENCE_LIEU,   s, ARG_QUELCONQUE)) v += PTS_PRESENCE;
    if (ai_fait_existe(b, FAIT_INNOCENCE,       s, ARG_QUELCONQUE)) v += PTS_INNOCENCE;
    return borner_score(v);
}

/* ---------- classement ---------- */
static const int *g_scores_tri;       /* contexte du comparateur */

static int cmp_rang(const void *a, const void *b)
{
    int x = *(const int *)a, y = *(const int *)b;
    if (g_scores_tri[y] != g_scores_tri[x]) return g_scores_tri[y] - g_scores_tri[x];
    return x - y;
}

/* ---------- contradictions ---------- */
static void lister_contradictions(const Game *g, Analyse *a)
{
    const BaseFaits *b = &g->base;
    a->nb_contradictions = 0;
    for (int i = 0; i < b->nb && a->nb_contradictions < MAX_CONTRADICTIONS; i++) {
        const Fait *f = &b->faits[i];
        if (f->type != FAIT_CONTRADICTION_ALIBI && f->type != FAIT_CONTRADICTION_MENSONGE)
            continue;
        Contradiction *c = &a->contradictions[a->nb_contradictions];
        const char *nom = g->suspects[f->suspect].nom;
        c->suspect = f->suspect;
        c->grave   = f->valeur;
        c->type    = f->type;
        if (f->type == FAIT_CONTRADICTION_ALIBI)
            snprintf(c->texte, MAX_TEXTE, f->valeur ? "%s : Faux alibi detecte" : "%s : Alibi douteux", nom);
        else
            snprintf(c->texte, MAX_TEXTE, "%s : Mensonge detecte (indice : %s)",
                     nom, g->indices[f->arg].nom);
        a->nb_contradictions++;
    }
}

void investigation_analyser(Game *g, Analyse *a)
{
    /* 1. collecte -> base de faits   2. inference (chainage avant) */
    ai_synchroniser_faits(g);
    ai_inferer(g);

    /* 3. contradictions   4. scores bornes */
    lister_contradictions(g, a);
    for (int s = 0; s < NB_SUSPECTS; s++) {
        a->scores[s] = calculer_score(g, s);
        g->suspects[s].score_suspicion = a->scores[s];
        a->rang[s] = s;
    }

    /* 5. tri des suspects */
    g_scores_tri = a->scores;
    qsort(a->rang, NB_SUSPECTS, sizeof a->rang[0], cmp_rang);

    /* 6. suggestions selon l'aide IA de la difficulte */
    int nb = (g->params.aide_ia == AIDE_FORTE) ? 5 :
             (g->params.aide_ia == AIDE_MOYENNE) ? 3 : 1;
    a->nb_suggestions = ai_suggerer(g, a->scores, a->suggestions, nb);

    /* conclusion */
    int top = a->rang[0];
    if (a->scores[top] <= 0)
        snprintf(a->conclusion, MAX_TEXTE, "Pas assez d'elements pour conclure.");
    else
        snprintf(a->conclusion, MAX_TEXTE, "%s est le plus suspect !", g->suspects[top].nom);
}
