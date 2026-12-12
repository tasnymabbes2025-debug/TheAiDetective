#ifndef EVIDENCE_H
#define EVIDENCE_H

#include "structures.h"

const char *nom_piece(Piece p);
/* "a la bibliotheque", "au salon", ... (pour construire des phrases) */
const char *lieu_phrase(Piece p);

/* visiter_piece(p) : sans cout. EASY : les indices de la piece apparaissent
   seuls (retourne leur nombre). MEDIUM/HARD : retourne 0. */
int visiter_piece(Game *g, Piece p);

/* 1 si l'indice peut etre collecte maintenant */
int indice_disponible(const Game *g, int id);

/* collecter_indice : 0 ok, -1 id invalide, -2 pas dans cette piece,
   -3 deja decouvert, -4 prerequis manquant (Hard). */
int collecter_indice(Game *g, int id);

int consulter_indices(const Game *g);
int nb_indices_decouverts(const Game *g);

#endif /* EVIDENCE_H */
