#ifndef INTERROGATION_H
#define INTERROGATION_H

#include <stddef.h>
#include "structures.h"

const char *texte_question(const Game *g, int q);

/* interroger(s, q) : 0 ok, -1 invalide, -2 quota epuise,
   -3 question deja posee a ce suspect (ne coute rien).
   Effets : historique[s][q] = 1, quota -1, pression +1,
   puis l'arbre de decision (ai.c) produit la reponse. */
int interroger(Game *g, int s, int q, char *rep, size_t taille);

/* presenter_preuve(s, i) : 0 ok, -1 invalide, -2 quota epuise,
   -3 deja presentee, -4 indice pas decouvert. Quota -1, pression +1. */
int presenter_preuve(Game *g, int s, int i, char *rep, size_t taille);

#endif /* INTERROGATION_H */
