#ifndef AI_H
#define AI_H

#include <stddef.h>
#include "structures.h"

#define NB_REGLES        8
#define ARG_QUELCONQUE  (-2)
#define MAX_VERIFS       12
#define MAX_SUGGESTIONS  8

/* ================= BASE DE FAITS ================= */
/* Ajoute un fait s'il n'existe pas deja. Retourne 1 si nouveau. */
int ai_ajouter_fait(BaseFaits *b, TypeFait type, int suspect, int arg,
                    int valeur, OrigineFait origine, int regle);
int ai_fait_existe(const BaseFaits *b, TypeFait type, int suspect, int arg);

/* Recopie l'etat du jeu (indices decouverts, alibis, declarations)
   dans la base sous forme de faits OBSERVES. */
void ai_synchroniser_faits(Game *g);

/* ================= MOTEUR D'INFERENCE ================= */
/* Chainage AVANT : applique les 8 regles SI/ALORS jusqu'au point fixe.
   Retourne le nombre de faits DEDUITS nouveaux. */
int ai_inferer(Game *g);
const char *ai_texte_regle(int index);   /* 0..NB_REGLES-1 */

/* ================= ARBRE DE DECISION (Module 1) ================= */
int  ai_question_liee(int categorie);                    /* categorie d'indice -> question */
int  ai_cache_quelque_chose(const Game *g, int s, int q);
int  ai_seuil_effectif(const Game *g, int s, int q);
Declaration ai_decider_declaration(const Game *g, int s, int q);
/* Decide, enregistre la declaration (et l'alibi), ecrit la reponse. */
void ai_repondre(Game *g, int s, int q, char *rep, size_t taille);
/* Reaction a une preuve presentee (peut faire craquer le suspect). */
void ai_reagir_preuve(Game *g, int s, int i, char *rep, size_t taille);

/* ================= CHAINAGE ARRIERE ================= */
typedef enum { VERIF_QUESTION = 0, VERIF_INDICE, VERIF_PREUVE } TypeVerif;
typedef struct {
    TypeVerif type;
    int       suspect;
    int       arg;
    char      texte[MAX_TEXTE];
} Verification;

/* But : "s est coupable". Remonte vers les sous-buts non encore etablis
   et liste ce qu'il faut verifier (questions / indices / preuves). */
int ai_chainage_arriere(const Game *g, int s, Verification out[], int max);

/* ================= SUGGESTION DE QUESTIONS (Module 3) ================= */
typedef struct {
    int  est_preuve;       /* 0 = question, 1 = presenter une preuve */
    int  suspect;
    int  arg;              /* id question ou id indice */
    int  score;
    char texte[MAX_TEXTE];
} Suggestion;

/* Score de pertinence + tri decroissant. Retourne le nombre ecrit (<= max). */
int ai_suggerer(const Game *g, const int scores[NB_SUSPECTS],
                Suggestion out[], int max);

#endif /* AI_H */
