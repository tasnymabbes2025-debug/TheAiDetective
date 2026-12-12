/* interrogation.c - quota, historique (suspect_id, question_id), pression */

#include <stdio.h>
#include "interrogation.h"
#include "ai.h"

const char *texte_question(const Game *g, int q)
{
    if (q < 0 || q >= NB_QUESTIONS) return "?";
    return g->questions[q].texte;
}

int interroger(Game *g, int s, int q, char *rep, size_t taille)
{
    if (s < 0 || s >= NB_SUSPECTS || q < 0 || q >= NB_QUESTIONS) return -1;
    if (g->questions_restantes <= 0)                             return -2;
    if (g->historique[s][q])                                     return -3;

    g->historique[s][q] = 1;
    g->questions_restantes--;
    g->questions_posees++;
    g->suspects[s].pression += 1;

    ai_repondre(g, s, q, rep, taille);
    return 0;
}

int presenter_preuve(Game *g, int s, int i, char *rep, size_t taille)
{
    if (s < 0 || s >= NB_SUSPECTS || i < 0 || i >= NB_INDICES_PARTIE) return -1;
    if (!g->indices[i].decouvert)                                     return -4;
    if (g->questions_restantes <= 0)                                  return -2;
    if (g->preuves_presentees[s][i])                                  return -3;

    g->preuves_presentees[s][i] = 1;
    g->questions_restantes--;
    g->questions_posees++;
    g->suspects[s].pression += 1;

    ai_reagir_preuve(g, s, i, rep, taille);
    return 0;
}
