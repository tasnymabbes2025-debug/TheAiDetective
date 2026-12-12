#ifndef INVESTIGATION_H
#define INVESTIGATION_H

#include "structures.h"
#include "ai.h"

/* Points (fonction d'evaluation). Chaque type de fait compte UNE fois par suspect. */
#define PTS_EMPREINTES      40
#define PTS_MOBILE          20
#define PTS_FAUX_ALIBI      30
#define PTS_CONTRADICTION   20   /* contradiction importante */
#define PTS_INNOCENCE      (-50)
#define PTS_ACCABLANT       15   /* extension : autre indice incriminant */
#define PTS_PRESENCE        15   /* extension : aveu de presence sur les lieux */

#define MAX_CONTRADICTIONS  16

typedef struct {
    int  suspect;
    int  grave;                 /* 1 = importante */
    int  type;                  /* FAIT_CONTRADICTION_ALIBI ou _MENSONGE */
    char texte[MAX_TEXTE];
} Contradiction;

typedef struct {
    int           scores[NB_SUSPECTS];          /* [0,100], indexe par id */
    int           rang[NB_SUSPECTS];            /* ids tries par score decroissant */
    Contradiction contradictions[MAX_CONTRADICTIONS];
    int           nb_contradictions;
    Suggestion    suggestions[MAX_SUGGESTIONS];
    int           nb_suggestions;
    char          conclusion[MAX_TEXTE];
} Analyse;

int  borner_score(int v);                       /* clamp [0,100] */
int  calculer_score(const Game *g, int s);

/* Pipeline complet : faits -> inference -> contradictions -> scores
   -> classement (qsort) -> suggestions. Met a jour suspects[].score_suspicion. */
void investigation_analyser(Game *g, Analyse *a);

#endif /* INVESTIGATION_H */
