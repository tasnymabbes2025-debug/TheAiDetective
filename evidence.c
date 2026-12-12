/* evidence.c - pieces, collecte d'indices, inventaire */

#include <stdio.h>
#include "evidence.h"

const char *nom_piece(Piece p)
{
    static const char *noms[NB_PIECES] =
        { "Bibliotheque", "Cuisine", "Chambre", "Jardin", "Salon" };
    int i = (int)p;
    return (i >= 0 && i < NB_PIECES) ? noms[i] : "?";
}

const char *lieu_phrase(Piece p)
{
    static const char *phrases[NB_PIECES] =
        { "a la bibliotheque", "a la cuisine", "dans la chambre",
          "au jardin", "au salon" };
    int i = (int)p;
    return (i >= 0 && i < NB_PIECES) ? phrases[i] : "ailleurs";
}

int indice_disponible(const Game *g, int id)
{
    if (id < 0 || id >= NB_INDICES_PARTIE) return 0;
    const Evidence *e = &g->indices[id];
    if (e->decouvert)                  return 0;
    if (e->piece != g->piece_courante) return 0;
    if (e->prerequis != AUCUN && !g->indices[e->prerequis].decouvert) return 0;
    return 1;
}

int visiter_piece(Game *g, Piece p)
{
    int n = 0;
    g->piece_courante = p;
    if (g->difficulte == EASY) {
        for (int i = 0; i < NB_INDICES_PARTIE; i++) {
            if (indice_disponible(g, i)) {
                g->indices[i].decouvert = 1;
                n++;
            }
        }
    }
    return n;
}

int collecter_indice(Game *g, int id)
{
    if (id < 0 || id >= NB_INDICES_PARTIE)        return -1;
    Evidence *e = &g->indices[id];
    if (e->decouvert)                             return -3;
    if (e->piece != g->piece_courante)            return -2;
    if (e->prerequis != AUCUN && !g->indices[e->prerequis].decouvert) return -4;
    e->decouvert = 1;
    return 0;
}

int nb_indices_decouverts(const Game *g)
{
    int n = 0;
    for (int i = 0; i < NB_INDICES_PARTIE; i++)
        if (g->indices[i].decouvert) n++;
    return n;
}

int consulter_indices(const Game *g)
{
    int n = 0;
    for (int i = 0; i < NB_INDICES_PARTIE; i++) {
        const Evidence *e = &g->indices[i];
        if (!e->decouvert) continue;
        printf("  [%d] %s (%s)\n      %s\n",
               e->id + 1, e->nom, nom_piece(e->piece), e->description);
        n++;
    }
    if (n == 0) printf("  Inventaire vide.\n");
    return n;
}
