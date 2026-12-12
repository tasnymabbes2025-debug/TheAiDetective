#ifndef STRUCTURES_H
#define STRUCTURES_H

/* ===================== CONSTANTES ===================== */
#define NB_SUSPECTS          5
#define NB_PIECES            5
#define NB_QUESTIONS         5    /* types de questions (par suspect) */
#define NB_SCENARIOS         5    /* S1..S5, chacun a un coupable different */
#define NB_INDICES_PARTIE    8    /* indices actifs dans une partie */
#define NB_CATEGORIES        8    /* 8 types d'indices (1 de chaque par partie) */
#define TAILLE_POOL          (2 * NB_CATEGORIES)   /* pool de 16 par scenario */

#define MAX_NOM              32
#define MAX_TEXTE            320
#define MAX_FAITS            160

#define AUCUN               (-1)  /* pour "pas de suspect associe", etc. */

/* ===================== ENUMERATIONS ===================== */
typedef enum {
    EASY = 0,
    MEDIUM,
    HARD
} Difficulte;

typedef enum {
    NERVEUX = 0,    /* Adam   : hesite face aux preuves */
    CALME,          /* Sarah  : repond de maniere posee */
    MENTEUR,        /* Youssef: dissimule des informations */
    HONNETE,        /* Lina   : declarations coherentes */
    INTELLIGENT     /* Daniel : justifie ses contradictions */
} Personnalite;

typedef enum {
    BIBLIOTHEQUE = 0,
    CUISINE,
    CHAMBRE,
    JARDIN,
    SALON
} Piece;

typedef enum {
    INDICE_INCRIMINANT = 0,  /* pointe vers un suspect */
    INDICE_INNOCENTANT,      /* prouve l'innocence d'un suspect */
    INDICE_NEUTRE            /* contexte / fausse piste */
} TypeIndice;

typedef enum {
    Q_LIEU = 0,       /* Ou etiez-vous au moment du crime ? */
    Q_RELATION,       /* Quelle relation avec la victime ? */
    Q_BRUIT,          /* Avez-vous entendu un bruit suspect ? */
    Q_LETTRE,         /* Que savez-vous de la lettre ? */
    Q_EMPREINTES      /* Pourquoi vos empreintes dans la bibliotheque ? */
} TypeQuestion;

typedef enum {
    PARTIE_EN_COURS = 0,
    PARTIE_VICTOIRE,
    PARTIE_DEFAITE
} EtatPartie;

typedef enum {
    AIDE_FAIBLE = 0,
    AIDE_MOYENNE,
    AIDE_FORTE
} NiveauAide;

/* Ce que le suspect a declare pour une question */
typedef enum {
    DECL_AUCUNE = 0,   /* pas encore pose */
    DECL_VERITE,       /* reponse sincere (rien a cacher) */
    DECL_MENSONGE,     /* dissimulation / fausse declaration */
    DECL_AVEU          /* admission (sous pression ou face a une preuve) */
} Declaration;

/* ===================== BASE DE FAITS (Chapitre 4) ===================== */
typedef enum {
    /* faits OBSERVES (par le joueur) */
    FAIT_INDICE_DECOUVERT = 0,   /* suspect = suspect associe, arg = id indice */
    FAIT_ALIBI_DECLARE,          /* arg = piece declaree */
    FAIT_DECLARATION,            /* arg = question, valeur = Declaration */
    /* faits DEDUITS (par le moteur d'inference) */
    FAIT_EMPREINTES_LIEU,
    FAIT_MOBILE,
    FAIT_INDICE_ACCABLANT,
    FAIT_PRESENCE_LIEU,
    FAIT_FAUX_ALIBI,             /* valeur = lieu atteste par l'indice */
    FAIT_CONTRADICTION_ALIBI,    /* valeur = 1 si importante */
    FAIT_CONTRADICTION_MENSONGE, /* arg = id indice, valeur = 1 si importante */
    FAIT_INNOCENCE,
    NB_TYPES_FAITS
} TypeFait;

typedef enum { ORIGINE_OBSERVE = 0, ORIGINE_DEDUIT } OrigineFait;

typedef struct {
    TypeFait    type;
    int         suspect;
    int         arg;
    int         valeur;
    OrigineFait origine;
    int         regle;      /* id de la regle qui l'a deduit, ou 0 */
} Fait;

typedef struct {
    Fait faits[MAX_FAITS];
    int  nb;
} BaseFaits;

/* ===================== STRUCTURES ===================== */

/* Un suspect */
typedef struct {
    int          id;
    char         nom[MAX_NOM];
    Personnalite personnalite;
    char         role[MAX_NOM];
    int          a_un_mobile;            /* 0/1 */
    int          faux_alibi;             /* 0/1 */
    int          coupable;               /* 0/1 */
    int          pression;               /* += 1 par question */
    int          score_suspicion;        /* borne [0,100] */
} Suspect;

/* Un indice */
typedef struct {
    int        id;
    int        categorie;                /* 0..7 : Empreintes, Lettre, Couteau, ... */
    char       nom[MAX_NOM];
    char       description[MAX_TEXTE];
    Piece      piece;
    TypeIndice type;
    int        suspect_associe;          /* id du suspect, ou AUCUN */
    int        decouvert;                /* 0/1 : devient 1 UNE seule fois */
    int        prerequis;                /* id d'un indice a trouver avant, ou AUCUN (Hard) */
} Evidence;

/* Une question (modele, commun a tous les suspects) */
typedef struct {
    int          id;
    TypeQuestion type;
    char         texte[MAX_TEXTE];
} Question;

/* Parametres de difficulte */
typedef struct {
    int        max_questions;
    int        max_accusations;
    int        seuil_pression;
    NiveauAide aide_ia;
    int        score_visible;            /* 0/1 */
} ParamsDifficulte;

/* Etat complet de la partie (= l'etat du probleme, Chapitre 2) */
typedef struct {
    /* configuration */
    Difficulte       difficulte;
    ParamsDifficulte params;
    int              scenario;           /* 0..NB_SCENARIOS-1 */
    int              coupable_id;

    /* donnees */
    Suspect          suspects[NB_SUSPECTS];
    Question         questions[NB_QUESTIONS];
    Evidence         indices[NB_INDICES_PARTIE];

    /* verite cachee sur les alibis */
    int              lieu_reel[NB_SUSPECTS];       /* ou il etait vraiment */
    int              alibi_declare[NB_SUSPECTS];   /* ce qu'il a declare, ou AUCUN */

    /* progression du joueur */
    Piece            piece_courante;
    int              questions_posees;
    int              questions_restantes;
    int              accusations_restantes;

    /* historique : cle (suspect_id, question_id) -> deja pose ? */
    int              historique[NB_SUSPECTS][NB_QUESTIONS];
    int              declaration[NB_SUSPECTS][NB_QUESTIONS];   /* Declaration */
    int              preuves_presentees[NB_SUSPECTS][NB_INDICES_PARTIE];

    /* systeme expert */
    BaseFaits        base;

    EtatPartie       etat;
} Game;

#endif /* STRUCTURES_H */
