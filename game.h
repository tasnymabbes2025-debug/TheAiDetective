#ifndef GAME_H
#define GAME_H

#include "structures.h"

/* Parametres selon la difficulte (20/3/2, 14/2/3, 10/1/4). */
void params_difficulte(Difficulte d, ParamsDifficulte *p);

/* Initialise toute la partie : scenario aleatoire S1..S5, 5 suspects,
   questions, pool de 16 indices -> 8 tires avec contraintes, scores = 0,
   pression = 0, questions posees = 0.
   graine = 0 -> basee sur l'heure ; graine > 0 -> reproductible (tests). */
void init_game(Game *g, Difficulte d, unsigned int graine);

const char *nom_difficulte(Difficulte d);

/* accuser(s) : transition finale.
   Retourne 1 = bonne accusation (victoire), 0 = mauvaise (tentative perdue,
   defaite si plus de tentatives), -1 = invalide / partie deja terminee. */
int accuser(Game *g, int s);

#endif /* GAME_H */
