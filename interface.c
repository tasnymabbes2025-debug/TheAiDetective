/* interface.c - interface graphique Raylib, d'apres la maquette "Suspicion"
   Ecrans : Menu, Instructions, Histoire, Difficulte, Carte du manoir,
            Inventaire des indices, Profils des suspects, Interrogatoire,
            Analyse IA, Accusation finale, Resultat.
   La logique du jeu et l'IA sont dans les autres modules : ici on ne fait
   que dessiner et transmettre les clics. Textes en ASCII (police par defaut). */

#include <stdio.h>
#include <string.h>
#include "raylib.h"
#include "structures.h"
#include "game.h"
#include "evidence.h"
#include "interrogation.h"
#include "investigation.h"
#include "interface.h"

#define LARGEUR 1280
#define HAUTEUR 720

/* ---------- palette (noir, gris fonce, rouge fonce, or, blanc) ---------- */
#define C_FOND      ((Color){10, 9, 14, 255})
#define C_PANNEAU   ((Color){22, 18, 24, 255})
#define C_OR        ((Color){214, 160, 60, 255})
#define C_OR_CLAIR  ((Color){255, 205, 100, 255})
#define C_OR_SOMBRE ((Color){110, 82, 40, 255})
#define C_TEXTE     ((Color){236, 226, 206, 255})
#define C_GRIS      ((Color){120, 114, 108, 255})
#define C_PARCHEMIN ((Color){212, 188, 148, 255})
#define C_ENCRE     ((Color){48, 32, 20, 255})
#define C_ROUGE     ((Color){176, 32, 32, 255})
#define C_VERT      ((Color){60, 170, 70, 255})
#define C_ORANGE    ((Color){232, 150, 30, 255})

typedef enum {
    E_MENU = 0, E_INSTRUCTIONS, E_HISTOIRE, E_DIFFICULTE, E_CARTE,
    E_INDICES, E_SUSPECTS, E_INTERRO, E_ANALYSE, E_ACCUSATION, E_RESULTAT
} Ecran;

typedef struct {
    Ecran      ecran;
    Game       g;
    Analyse    analyse;
    int        partie_active;
    Difficulte diff;
    int        quitter;
    int        piece_ouverte;      /* -1 = aucune */
    int        indice_sel;         /* -1 = aucun  */
    int        suspect_cour;
    int        mode_preuve;
    int        accuse_sel;
    char       reponse[NB_SUSPECTS][480];
    char       message[200];
    float      message_timer;
} UI;

static UI ui;

static const char *LIBELLE_PERSO[NB_SUSPECTS] =
    { "Nerveux", "Calme", "Menteur", "Honnete", "Intelligent" };

static const Color COUL_PORTRAIT[NB_SUSPECTS] = {
    {120, 96, 80, 255}, {150, 110, 90, 255}, {100, 84, 74, 255},
    {160, 120, 100, 255}, {130, 126, 126, 255}
};

/* ====================================================================
   OUTILS DE DESSIN
   ==================================================================== */

static void texte_centre(const char *t, int cx, int y, int taille, Color c)
{
    DrawText(t, cx - MeasureText(t, taille) / 2, y, taille, c);
}

static void cadre(Rectangle r, Color fond, Color bord)
{
    /* Double cadre dore, ombre profonde et petits ornements victoriens. */
    DrawRectangle((int)r.x + 5, (int)r.y + 7, (int)r.width, (int)r.height,
                  (Color){0, 0, 0, 150});
    DrawRectangleGradientV((int)r.x, (int)r.y, (int)r.width, (int)r.height,
                           fond, (Color){7, 6, 10, 255});
    DrawRectangleLinesEx(r, 2, bord);
    DrawRectangleLinesEx((Rectangle){r.x + 5, r.y + 5, r.width - 10, r.height - 10},
                         1, Fade(bord, 0.48f));
    const float k = 13.0f;
    /* coins en forme de petits motifs de ferronnerie */
    DrawLineEx((Vector2){r.x+8,r.y+8}, (Vector2){r.x+8+k,r.y+8}, 2, C_OR_CLAIR);
    DrawLineEx((Vector2){r.x+8,r.y+8}, (Vector2){r.x+8,r.y+8+k}, 2, C_OR_CLAIR);
    DrawLineEx((Vector2){r.x+r.width-8,r.y+8}, (Vector2){r.x+r.width-8-k,r.y+8}, 2, C_OR_CLAIR);
    DrawLineEx((Vector2){r.x+r.width-8,r.y+8}, (Vector2){r.x+r.width-8,r.y+8+k}, 2, C_OR_CLAIR);
    DrawLineEx((Vector2){r.x+8,r.y+r.height-8}, (Vector2){r.x+8+k,r.y+r.height-8}, 2, C_OR_CLAIR);
    DrawLineEx((Vector2){r.x+8,r.y+r.height-8}, (Vector2){r.x+8,r.y+r.height-8-k}, 2, C_OR_CLAIR);
    DrawLineEx((Vector2){r.x+r.width-8,r.y+r.height-8}, (Vector2){r.x+r.width-8-k,r.y+r.height-8}, 2, C_OR_CLAIR);
    DrawLineEx((Vector2){r.x+r.width-8,r.y+r.height-8}, (Vector2){r.x+r.width-8,r.y+r.height-8-k}, 2, C_OR_CLAIR);
}

static int survol(Rectangle r)
{
    return CheckCollisionPointRec(GetMousePosition(), r);
}

/* bouton "immediate mode" : retourne 1 au clic */
static int bouton(Rectangle r, const char *label, int actif)
{
    int over = actif && survol(r);
    Color fond = over ? (Color){70, 46, 16, 255} : (Color){24, 19, 24, 255};
    Color bord = !actif ? (Color){70, 62, 54, 255} : (over ? C_OR_CLAIR : C_OR);
    cadre(r, fond, bord);
    if (actif) {
        DrawLineEx((Vector2){r.x+12,r.y+5}, (Vector2){r.x+r.width-12,r.y+5}, 1, Fade(C_OR_CLAIR, over ? 0.9f : 0.35f));
        if (over) DrawRectangleLinesEx((Rectangle){r.x+2,r.y+2,r.width-4,r.height-4},1,C_OR_CLAIR);
    }
    int taille = 22;
    while (MeasureText(label, taille) > (int)r.width - 24 && taille > 12) taille--;
    texte_centre(label, (int)(r.x + r.width / 2), (int)(r.y + r.height / 2) - taille / 2,
                 taille, actif ? C_TEXTE : C_GRIS);
    return over && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
}

/* texte avec retour a la ligne automatique */
static void paragraphe(const char *texte, Rectangle z, int taille, Color c)
{
    char ligne[320] = "";
    char mot[64];
    int y = (int)z.y;
    const char *p = texte;
    while (*p) {
        int n = 0;
        while (*p && *p != ' ' && n < 63) mot[n++] = *p++;
        mot[n] = '\0';
        while (*p == ' ') p++;
        char essai[320];
        snprintf(essai, sizeof essai, "%s%s%s", ligne, ligne[0] ? " " : "", mot);
        if (MeasureText(essai, taille) > (int)z.width && ligne[0]) {
            DrawText(ligne, (int)z.x, y, taille, c);
            y += taille + 6;
            snprintf(ligne, sizeof ligne, "%s", mot);
        } else {
            snprintf(ligne, sizeof ligne, "%s", essai);
        }
    }
    if (ligne[0]) DrawText(ligne, (int)z.x, y, taille, c);
}

static void fond_jeu(void)
{
    DrawRectangleGradientV(0, 0, LARGEUR, HAUTEUR, (Color){22, 18, 25, 255}, (Color){5, 5, 9, 255});
    /* Vignettage et lignes discretes pour evoquer un vieux panneau de bois. */
    for (int y = 18; y < HAUTEUR; y += 54)
        DrawLine(0, y, LARGEUR, y, (Color){72, 49, 31, 24});
    DrawRectangleLinesEx((Rectangle){8, 8, LARGEUR-16, HAUTEUR-16}, 2, (Color){126, 88, 43, 170});
    DrawRectangleLinesEx((Rectangle){14, 14, LARGEUR-28, HAUTEUR-28}, 1, (Color){220, 169, 86, 65});
    for (int i=0; i<28; ++i) {
        int x = 24 + (i*173) % (LARGEUR-48);
        int y = 24 + (i*97) % (HAUTEUR-48);
        DrawCircle(x, y, 1.2f, (Color){218, 169, 91, 32});
    }
}

static void titre_ecran(const char *t)
{
    cadre((Rectangle){LARGEUR / 2 - 255, 16, 510, 62}, (Color){14, 11, 16, 255}, C_OR);
    DrawLine(300, 47, 430, 47, C_OR_SOMBRE);
    DrawLine(850, 47, 980, 47, C_OR_SOMBRE);
    DrawCircle(290, 47, 3, C_OR_CLAIR);
    DrawCircle(990, 47, 3, C_OR_CLAIR);
    texte_centre(t, LARGEUR / 2, 29, 31, C_OR_CLAIR);
}

static void portrait(Rectangle r, int s, int selectionne)
{
    cadre(r, (Color){16, 14, 20, 255}, selectionne ? C_OR_CLAIR : C_OR_SOMBRE);
    BeginScissorMode((int)r.x + 3, (int)r.y + 3, (int)r.width - 6, (int)r.height - 6);
    DrawRectangleGradientV((int)r.x, (int)r.y, (int)r.width, (int)r.height,
                           (Color){34, 28, 36, 255}, (Color){12, 10, 14, 255});
    Color c = COUL_PORTRAIT[s];
    int cx = (int)(r.x + r.width / 2);
    DrawEllipse(cx, (int)(r.y + r.height * 0.95f), r.width * 0.38f, r.height * 0.34f,
                (Color){44, 40, 52, 255});                           /* epaules */
    DrawCircle(cx, (int)(r.y + r.height * 0.40f), r.width * 0.19f, c);   /* visage */
    DrawEllipse(cx, (int)(r.y + r.height * 0.30f), r.width * 0.21f, r.width * 0.12f,
                (Color){28, 22, 20, 255});                           /* cheveux */
    if (s == 1 || s == 4)                                            /* lunettes */
        DrawRectangleLines(cx - (int)(r.width * 0.15f), (int)(r.y + r.height * 0.38f),
                           (int)(r.width * 0.30f), (int)(r.height * 0.06f), C_GRIS);
    EndScissorMode();
}

static void icone_indice(int cat, Rectangle r, Color c)
{
    float cx = r.x + r.width / 2, cy = r.y + r.height / 2, u = r.width / 5;
    switch (cat) {
    case 0:  /* Empreintes */
        for (int i = 1; i <= 4; i++) DrawCircleLines((int)cx, (int)cy, u * i * 0.55f, c);
        DrawLineEx((Vector2){cx - u, cy + u * 2}, (Vector2){cx + u, cy - u * 2}, 2, c);
        break;
    case 1:  /* Lettre */
        DrawRectangleLinesEx((Rectangle){cx - u * 2, cy - u * 1.3f, u * 4, u * 2.6f}, 2, c);
        DrawLineEx((Vector2){cx - u * 2, cy - u * 1.3f}, (Vector2){cx, cy + u * 0.2f}, 2, c);
        DrawLineEx((Vector2){cx + u * 2, cy - u * 1.3f}, (Vector2){cx, cy + u * 0.2f}, 2, c);
        break;
    case 2:  /* Couteau */
        DrawLineEx((Vector2){cx - u * 2, cy + u * 2}, (Vector2){cx + u * 1.6f, cy - u * 1.6f}, 5, c);
        DrawLineEx((Vector2){cx - u * 2.2f, cy + u * 0.8f}, (Vector2){cx - u * 0.8f, cy + u * 2.2f}, 3, c);
        break;
    case 3:  /* Temoin */
        DrawCircleLines((int)cx, (int)(cy - u), u * 0.9f, c);
        DrawTriangleLines((Vector2){cx, cy - u * 0.1f}, (Vector2){cx - u * 1.6f, cy + u * 2},
                          (Vector2){cx + u * 1.6f, cy + u * 2}, c);
        break;
    case 4:  /* Bijou */
        DrawCircleLines((int)cx, (int)(cy + u * 0.5f), u * 1.5f, c);
        DrawCircleLines((int)cx, (int)(cy + u * 0.5f), u * 1.2f, c);
        DrawTriangleLines((Vector2){cx, cy - u * 2}, (Vector2){cx - u * 0.7f, cy - u * 1.1f},
                          (Vector2){cx + u * 0.7f, cy - u * 1.1f}, c);
        break;
    case 5:  /* Photo */
        DrawRectangleLinesEx((Rectangle){cx - u * 1.8f, cy - u * 1.8f, u * 3.6f, u * 3.6f}, 2, c);
        DrawCircleLines((int)cx, (int)(cy - u * 0.5f), u * 0.6f, c);
        DrawLineEx((Vector2){cx - u * 1.2f, cy + u * 1.4f}, (Vector2){cx + u * 1.2f, cy + u * 1.4f}, 2, c);
        break;
    case 6:  /* Telephone */
        DrawRectangleLinesEx((Rectangle){cx - u * 1.1f, cy - u * 2, u * 2.2f, u * 4}, 2, c);
        DrawCircleLines((int)cx, (int)(cy + u * 1.5f), u * 0.25f, c);
        break;
    default: /* Robe */
        DrawTriangleLines((Vector2){cx, cy - u * 2}, (Vector2){cx - u * 1.8f, cy + u * 2},
                          (Vector2){cx + u * 1.8f, cy + u * 2}, c);
        DrawLineEx((Vector2){cx - u * 0.6f, cy - u * 1.2f}, (Vector2){cx + u * 0.6f, cy - u * 1.2f}, 2, c);
        break;
    }
}

static void afficher_message(const char *t)
{
    snprintf(ui.message, sizeof ui.message, "%s", t);
    ui.message_timer = 3.5f;
}

/* ====================================================================
   ACTIONS
   ==================================================================== */

static void demarrer_partie(void)
{
    init_game(&ui.g, ui.diff, 0);
    ui.partie_active = 1;
    ui.piece_ouverte = -1;
    ui.indice_sel    = -1;
    ui.suspect_cour  = 0;
    ui.mode_preuve   = 0;
    ui.accuse_sel    = -1;
    for (int s = 0; s < NB_SUSPECTS; s++) ui.reponse[s][0] = '\0';
    ui.ecran = E_HISTOIRE;
}

/* barre du bas : navigation + etat de la partie */
static void barre_navigation(void)
{
    const char *noms[5]  = { "Carte", "Indices", "Suspects", "Analyse IA", "Accuser" };
    const Ecran cibles[5] = { E_CARTE, E_INDICES, E_SUSPECTS, E_ANALYSE, E_ACCUSATION };

    DrawRectangle(0, 650, LARGEUR, 70, (Color){8, 7, 11, 255});
    DrawLine(0, 650, LARGEUR, 650, C_OR_SOMBRE);
    for (int i = 0; i < 5; i++) {
        Rectangle r = { 40.0f + i * 150.0f, 662, 140, 44 };
        int courant = (ui.ecran == cibles[i]) || (i == 2 && ui.ecran == E_INTERRO);
        if (bouton(r, noms[i], !courant)) ui.ecran = cibles[i];
        if (courant) DrawRectangleLinesEx(r, 3, C_OR_CLAIR);
    }
    char buf[128];
    snprintf(buf, sizeof buf, "Questions : %d/%d     Accusations : %d/%d",
             ui.g.questions_restantes, ui.g.params.max_questions,
             ui.g.accusations_restantes, ui.g.params.max_accusations);
    DrawText(buf, 820, 674, 20, C_TEXTE);
}

/* ====================================================================
   ECRANS
   ==================================================================== */

static void decor_nuit(void)
{
    DrawRectangleGradientV(0, 0, LARGEUR, HAUTEUR, (Color){13, 16, 31, 255}, (Color){3, 4, 9, 255});
    /* lune et ciel brumeux */
    DrawCircle(210, 128, 58, (Color){226, 224, 211, 255});
    DrawCircle(232, 111, 52, (Color){13, 16, 31, 255});
    for (int i=0; i<34; ++i) DrawCircle((i*113)%LARGEUR, (i*71)%330, 1.4f, (Color){224,210,174,100});
    DrawRectangleGradientV(0, 310, LARGEUR, 300, (Color){25,24,34,80}, (Color){4,5,10,220});
    /* silhouettes de maisons en arriere-plan */
    for (int b=0; b<8; ++b) {
        int x=b*175-25, h=150+(b*43)%110;
        DrawRectangle(x, 610-h, 150, h, (Color){8,8,14,255});
        DrawTriangle((Vector2){x+75,610-h-65},(Vector2){x-8,610-h},(Vector2){x+158,610-h},(Color){8,8,14,255});
        for(int w=0;w<3;w++) DrawRectangle(x+20+w*43, 610-h+35, 16, 27, (w+b)%3 ? (Color){104,76,44,180} : (Color){225,166,76,220});
    }
    /* manoir central */
    DrawRectangle(330, 280, 520, 340, (Color){9, 8, 13, 255});
    DrawTriangle((Vector2){590, 170}, (Vector2){300, 300}, (Vector2){880, 300}, (Color){9, 8, 13, 255});
    DrawRectangle(400, 205, 54, 90, (Color){9,8,13,255});
    DrawRectangle(725, 205, 54, 90, (Color){9,8,13,255});
    for (int ry=0; ry<3; ++ry) for(int rx=0; rx<7; ++rx) {
        int x=365+rx*68, y=330+ry*83;
        DrawRectangle(x,y,28,43,((rx+ry*2)%3) ? (Color){194,132,55,220} : (Color){28,25,32,255});
        DrawRectangleLines(x,y,28,43,(Color){80,58,38,255});
    }
    DrawRectangle(555, 480, 70, 140, (Color){4,4,8,255});
    DrawCircle(590, 475, 35, (Color){4,4,8,255});
    /* detective en silhouette, chapeau et manteau */
    DrawEllipse(130, 635, 126, 250, (Color){3,3,7,255});
    DrawCircle(130, 397, 43, (Color){3,3,7,255});
    DrawEllipse(130, 368, 83, 13, (Color){3,3,7,255});
    DrawRectangle(91, 329, 78, 43, (Color){3,3,7,255});
    DrawLineEx((Vector2){52,510},(Vector2){15,700},7,(Color){3,3,7,255});
    DrawRectangleLinesEx((Rectangle){8,8,LARGEUR-16,HAUTEUR-16},2,(Color){166,116,57,190});
}

static void ecran_menu(void)
{
    decor_nuit();
    DrawText("SUSPICION", 690, 60, 90, C_OR);
    DrawText("Un meurtre... cinq suspects... une seule verite.", 700, 160, 22, C_TEXTE);

    Rectangle r = { 740, 250, 420, 56 };
    if (bouton(r, "Nouvelle Partie", 1)) ui.ecran = E_DIFFICULTE;
    r.y += 72;
    if (bouton(r, "Histoire / Case Briefing", 1)) ui.ecran = E_HISTOIRE;
    r.y += 72;
    if (bouton(r, "Continuer", ui.partie_active)) ui.ecran = E_CARTE;
    r.y += 72;
    if (bouton(r, "Instructions", 1)) ui.ecran = E_INSTRUCTIONS;
    r.y += 72;
    if (bouton(r, "Quitter", 1)) ui.quitter = 1;
}

static void ecran_instructions(void)
{
    fond_jeu();
    titre_ecran("Instructions");
    cadre((Rectangle){120, 100, 1040, 480}, C_PARCHEMIN, C_OR);
    const char *lignes[] = {
        "1. Explorez les 5 pieces du manoir pour trouver des indices (8 par partie).",
        "2. Interrogez les suspects : chaque question coute 1 du quota, et augmente leur pression.",
        "3. Poser deux fois la meme question au meme suspect ne compte qu'une fois.",
        "4. Presentez un indice a un suspect : un menteur peut craquer.",
        "5. Consultez l'Analyse IA : scores de suspicion, contradictions et questions suggerees.",
        "6. Accusez le coupable. Une mauvaise accusation coute une tentative.",
        "Facile : indices visibles, aide forte. Moyenne : collecte manuelle.",
        "Difficile : indices dans l'ordre, scores masques, aide faible."
    };
    for (int i = 0; i < 8; i++)
        paragraphe(lignes[i], (Rectangle){160, 130.0f + i * 54, 960, 50}, 22, C_ENCRE);
    if (bouton((Rectangle){60, 640, 160, 50}, "Retour", 1)) ui.ecran = E_MENU;
}

static void ecran_histoire(void)
{
    fond_jeu();
    titre_ecran("L'Histoire");
    cadre((Rectangle){90, 100, 1100, 470}, C_PARCHEMIN, C_OR);
    /* "photo" de la scene */
    DrawRectangle(130, 140, 380, 390, (Color){34, 26, 24, 255});
    DrawRectangle(160, 440, 320, 60, (Color){92, 24, 24, 255});
    DrawEllipse(300, 430, 120, 36, (Color){226, 222, 214, 255});
    DrawCircle(200, 190, 12, (Color){255, 190, 90, 255});
    paragraphe("Dans la nuit du 14 octobre, un meurtre a ete commis dans le manoir familial des Montclair.",
               (Rectangle){560, 150, 580, 100}, 24, C_ENCRE);
    paragraphe("La victime : Richard Montclair, un homme d'affaires respecte.",
               (Rectangle){560, 260, 580, 80}, 24, C_ENCRE);
    paragraphe("Cinq personnes etaient presentes au manoir ce soir-la : Adam, Sarah, Youssef, Lina et Daniel.",
               (Rectangle){560, 340, 580, 100}, 24, C_ENCRE);
    paragraphe("Mais l'un d'entre eux est le meurtrier.",
               (Rectangle){560, 440, 580, 60}, 24, C_ENCRE);

    const char *lib = ui.partie_active ? "Commencer l'enquete" : "Nouvelle partie";
    if (bouton((Rectangle){LARGEUR / 2 - 170, 590, 340, 52}, lib, 1))
        ui.ecran = ui.partie_active ? E_CARTE : E_DIFFICULTE;
    if (bouton((Rectangle){60, 590, 160, 52}, "Menu", 1)) ui.ecran = E_MENU;
}

static void ecran_difficulte(void)
{
    fond_jeu();
    titre_ecran("Choisissez la difficulte");
    const char *noms[3]  = { "Facile", "Moyenne", "Difficile" };
    const char *aide[3]  = { "Forte", "Moyenne", "Faible" };
    for (int d = 0; d < 3; d++) {
        ParamsDifficulte p;
        params_difficulte((Difficulte)d, &p);
        Rectangle r = { 150.0f + d * 360.0f, 130, 320, 400 };
        int sel = (ui.diff == (Difficulte)d);
        cadre(r, sel ? (Color){40, 28, 12, 255} : (Color){18, 15, 20, 255}, sel ? C_OR_CLAIR : C_OR_SOMBRE);
        if (sel) DrawRectangleLinesEx(r, 4, C_OR_CLAIR);
        for (int e = 0; e <= d; e++) DrawText("*", (int)(r.x + r.width / 2 - 30 + e * 24), 150, 40, C_OR);
        texte_centre(noms[d], (int)(r.x + r.width / 2), 210, 34, C_TEXTE);
        char b[80];
        snprintf(b, sizeof b, "%d questions", p.max_questions);
        DrawText(b, (int)r.x + 50, 280, 22, C_TEXTE);
        snprintf(b, sizeof b, "%d accusation%s", p.max_accusations, p.max_accusations > 1 ? "s" : "");
        DrawText(b, (int)r.x + 50, 320, 22, C_TEXTE);
        snprintf(b, sizeof b, "Aide IA : %s", aide[d]);
        DrawText(b, (int)r.x + 50, 360, 22, C_TEXTE);
        snprintf(b, sizeof b, "Score visible : %s", p.score_visible ? "Oui" : "Non");
        DrawText(b, (int)r.x + 50, 400, 22, C_TEXTE);
        /* chapeau */
        DrawEllipse((int)(r.x + r.width / 2), 470, 70, 16, C_OR_SOMBRE);
        DrawRectangle((int)(r.x + r.width / 2) - 36, 436, 72, 34, C_OR_SOMBRE);
        if (survol(r) && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) ui.diff = (Difficulte)d;
    }
    if (bouton((Rectangle){150, 580, 180, 54}, "Retour", 1)) ui.ecran = E_MENU;
    if (bouton((Rectangle){950, 580, 180, 54}, "Confirmer", 1)) demarrer_partie();
}

static void ecran_carte(void)
{
    fond_jeu();
    titre_ecran("Carte du Manoir");
    const Rectangle salles[NB_PIECES] = {
        {60, 110, 190, 130},    /* Bibliotheque */
        {60, 270, 190, 130},    /* Cuisine      */
        {480, 110, 190, 130},   /* Chambre      */
        {480, 270, 190, 130},   /* Jardin       */
        {270, 110, 190, 130}    /* Salon        */
    };
    for (int p = 0; p < NB_PIECES; p++) {
        int courant = (ui.g.piece_courante == (Piece)p) && ui.piece_ouverte == p;
        int over = survol(salles[p]);
        cadre(salles[p], over ? (Color){80, 56, 28, 255} : (Color){56, 40, 24, 255},
              courant ? C_OR_CLAIR : C_OR);
        texte_centre(nom_piece((Piece)p), (int)(salles[p].x + salles[p].width / 2),
                     (int)salles[p].y + 52, 26, C_TEXTE);
        if (over && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
            int n = visiter_piece(&ui.g, (Piece)p);
            ui.piece_ouverte = p;
            if (ui.g.difficulte == EASY) {
                char b[100];
                snprintf(b, sizeof b, n > 0 ? "%d indice(s) apparaissent dans l'inventaire !" : "Rien de nouveau ici.", n);
                afficher_message(b);
            }
        }
    }
    /* cour centrale avec fontaine */
    DrawRectangle(270, 270, 190, 130, (Color){28, 58, 32, 255});
    DrawCircle(365, 335, 34, (Color){60, 90, 110, 255});
    DrawCircleLines(365, 335, 34, C_GRIS);
    DrawCircle(365, 335, 8, (Color){140, 170, 190, 255});

    DrawText("Cliquez sur une piece pour enqueter.", 60, 430, 20, C_GRIS);

    /* panneau parchemin */
    Rectangle pan = { 710, 110, 520, 500 };
    cadre(pan, C_PARCHEMIN, C_OR);
    if (ui.piece_ouverte < 0) {
        paragraphe("Choisissez une piece pour enqueter et rechercher des indices.",
                   (Rectangle){740, 150, 460, 100}, 26, C_ENCRE);
        return;
    }
    char t[100];
    snprintf(t, sizeof t, "%s", nom_piece((Piece)ui.piece_ouverte));
    DrawText(t, 740, 135, 32, C_ENCRE);

    if (ui.g.difficulte == EASY) {
        DrawText("Indices trouves ici :", 740, 190, 22, C_ENCRE);
        int y = 225, n = 0;
        for (int i = 0; i < NB_INDICES_PARTIE; i++)
            if (ui.g.indices[i].decouvert && ui.g.indices[i].piece == (Piece)ui.piece_ouverte) {
                DrawText(ui.g.indices[i].nom, 760, y, 24, C_ENCRE); y += 36; n++;
            }
        if (n == 0) DrawText("(rien)", 760, y, 22, C_GRIS);
        return;
    }
    DrawText("Objets a examiner :", 740, 190, 22, C_ENCRE);
    int y = 225, n = 0;
    for (int i = 0; i < NB_INDICES_PARTIE; i++) {
        if (!indice_disponible(&ui.g, i)) continue;
        if (bouton((Rectangle){740, (float)y, 440, 44}, ui.g.indices[i].nom, 1)) {
            if (collecter_indice(&ui.g, i) == 0) {
                afficher_message("Indice collecte !");
                ui.indice_sel = i;
            }
        }
        y += 54; n++;
    }
    if (n == 0) DrawText("Rien (de plus) a examiner ici.", 740, y, 22, C_GRIS);
}

static void ecran_indices(void)
{
    fond_jeu();
    titre_ecran("Inventaire des Indices");
    for (int i = 0; i < NB_INDICES_PARTIE; i++) {
        Rectangle r = { 60.0f + (i % 4) * 150.0f, 120.0f + (i / 4) * 165.0f, 135, 150 };
        const Evidence *e = &ui.g.indices[i];
        int sel = (ui.indice_sel == i);
        cadre(r, (Color){20, 16, 22, 255}, sel ? C_OR_CLAIR : C_OR_SOMBRE);
        if (e->decouvert) {
            icone_indice(e->categorie, (Rectangle){r.x, r.y + 10, r.width, 90}, C_OR);
            texte_centre(e->nom, (int)(r.x + r.width / 2), (int)r.y + 115, 20, C_TEXTE);
            if (survol(r) && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) ui.indice_sel = i;
        } else {
            texte_centre("?", (int)(r.x + r.width / 2), (int)r.y + 45, 60, (Color){60, 54, 50, 255});
        }
    }
    char b[80];
    snprintf(b, sizeof b, "%d / %d indices decouverts", nb_indices_decouverts(&ui.g), NB_INDICES_PARTIE);
    DrawText(b, 60, 470, 22, C_TEXTE);

    Rectangle det = { 700, 110, 530, 420 };
    cadre(det, (Color){18, 14, 20, 255}, C_OR);
    if (ui.indice_sel >= 0 && ui.g.indices[ui.indice_sel].decouvert) {
        const Evidence *e = &ui.g.indices[ui.indice_sel];
        texte_centre(e->nom, (int)(det.x + det.width / 2), 135, 32, C_OR_CLAIR);
        icone_indice(e->categorie, (Rectangle){det.x + det.width / 2 - 60, 180, 120, 100}, C_OR);
        paragraphe(e->description, (Rectangle){730, 310, 470, 120}, 22, C_TEXTE);
        snprintf(b, sizeof b, "Trouve : %s", nom_piece(e->piece));
        DrawText(b, 730, 480, 20, C_GRIS);
    } else {
        paragraphe("Selectionnez un indice pour lire sa description.", (Rectangle){730, 150, 470, 80}, 22, C_GRIS);
    }
}

static void ecran_suspects(void)
{
    fond_jeu();
    titre_ecran("Profils des Suspects");
    for (int s = 0; s < NB_SUSPECTS; s++) {
        Rectangle r = { 40.0f + s * 244.0f, 110, 224, 330 };
        portrait((Rectangle){r.x, r.y, r.width, 250}, s, survol(r));
        texte_centre(ui.g.suspects[s].nom, (int)(r.x + r.width / 2), (int)r.y + 258, 26, C_TEXTE);
        texte_centre(LIBELLE_PERSO[s], (int)(r.x + r.width / 2), (int)r.y + 290, 20, C_GRIS);
        /* pression */
        int pr = ui.g.suspects[s].pression;
        char b[40];
        snprintf(b, sizeof b, "Pression : %d", pr);
        texte_centre(b, (int)(r.x + r.width / 2), (int)r.y + 312, 18, pr >= ui.g.params.seuil_pression ? C_ROUGE : C_GRIS);
        if (survol(r) && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
            ui.suspect_cour = s;
            ui.mode_preuve = 0;
            ui.ecran = E_INTERRO;
        }
    }
    texte_centre("Selectionnez un suspect pour l'interroger.", LARGEUR / 2, 480, 24, C_TEXTE);
}

static void ecran_interro(void)
{
    fond_jeu();
    titre_ecran("Interrogatoire");
    int s = ui.suspect_cour;
    portrait((Rectangle){50, 110, 250, 330}, s, 1);
    texte_centre(ui.g.suspects[s].nom, 175, 452, 28, C_TEXTE);
    char b[100];
    snprintf(b, sizeof b, "%s - pression %d / %d", LIBELLE_PERSO[s],
             ui.g.suspects[s].pression, ui.g.params.seuil_pression);
    texte_centre(b, 175, 486, 18, C_GRIS);

    /* bulle de dialogue */
    cadre((Rectangle){340, 100, 880, 150}, C_PARCHEMIN, C_OR);
    if (ui.reponse[s][0])
        paragraphe(ui.reponse[s], (Rectangle){365, 118, 830, 120}, 22, C_ENCRE);
    else
        paragraphe("Posez vos questions, detective.", (Rectangle){365, 118, 830, 120}, 24, C_ENCRE);

    char rep[480];
    int code = 99;
    if (!ui.mode_preuve) {
        for (int q = 0; q < NB_QUESTIONS; q++) {
            int deja = ui.g.historique[s][q];
            Rectangle r = { 340, 270.0f + q * 54, 880, 46 };
            char lib[400];
            snprintf(lib, sizeof lib, "%s%s", texte_question(&ui.g, q), deja ? "   (posee)" : "");
            if (bouton(r, lib, !deja && ui.g.questions_restantes > 0))
                code = interroger(&ui.g, s, q, rep, sizeof rep);
        }
        if (bouton((Rectangle){340, 550, 880, 46}, "Presenter une preuve...", ui.g.questions_restantes > 0))
            ui.mode_preuve = 1;
    } else {
        DrawText("Quel indice presenter ?", 340, 262, 22, C_TEXTE);
        int n = 0;
        for (int i = 0; i < NB_INDICES_PARTIE; i++) {
            if (!ui.g.indices[i].decouvert) continue;
            Rectangle r = { 340.0f + (n % 2) * 445.0f, 296.0f + (n / 2) * 52.0f, 435, 44 };
            int deja = ui.g.preuves_presentees[s][i];
            char lib[100];
            snprintf(lib, sizeof lib, "%s%s", ui.g.indices[i].nom, deja ? " (presente)" : "");
            if (bouton(r, lib, !deja && ui.g.questions_restantes > 0))
                code = presenter_preuve(&ui.g, s, i, rep, sizeof rep);
            n++;
        }
        if (n == 0) DrawText("Vous n'avez encore aucun indice.", 340, 300, 22, C_GRIS);
        if (bouton((Rectangle){340, 550, 880, 46}, "Retour aux questions", 1)) ui.mode_preuve = 0;
    }
    if (code == 0) {
        snprintf(ui.reponse[s], sizeof ui.reponse[s], "%s", rep);
        ui.mode_preuve = 0;
    } else if (code != 99) {
        afficher_message("Action impossible.");
    }
    if (ui.g.questions_restantes <= 0) DrawText("Plus de questions disponibles !", 340, 612, 22, C_ROUGE);
    if (bouton((Rectangle){50, 560, 160, 46}, "Retour", 1)) ui.ecran = E_SUSPECTS;
}

static void ecran_analyse(void)
{
    fond_jeu();
    titre_ecran("Analyse IA");
    investigation_analyser(&ui.g, &ui.analyse);
    const Analyse *a = &ui.analyse;
    int visible = ui.g.params.score_visible;

    /* scores */
    cadre((Rectangle){40, 95, 540, 340}, (Color){16, 13, 18, 255}, C_OR);
    texte_centre("Scores de suspicion", 310, 108, 24, C_TEXTE);
    for (int r = 0; r < NB_SUSPECTS; r++) {
        int s = visible ? a->rang[r] : r;
        float y = 150.0f + r * 56.0f;
        portrait((Rectangle){60, y, 42, 46}, s, 0);
        DrawText(ui.g.suspects[s].nom, 118, (int)y + 14, 22, C_TEXTE);
        if (visible) {
            int v = a->scores[s];
            Color c = v >= 70 ? C_ROUGE : v >= 40 ? C_ORANGE : C_VERT;
            DrawRectangle(240, (int)y + 16, 220, 14, (Color){40, 36, 40, 255});
            DrawRectangle(240, (int)y + 16, 220 * v / 100, 14, c);
            char b[16]; snprintf(b, sizeof b, "%d%%", v);
            DrawText(b, 478, (int)y + 12, 22, C_TEXTE);
        } else {
            DrawText("??? (score masque)", 240, (int)y + 14, 20, C_GRIS);
        }
    }

    /* contradictions */
    cadre((Rectangle){610, 95, 630, 340}, (Color){16, 13, 18, 255}, C_OR);
    texte_centre("Contradictions detectees :", 925, 108, 24, C_TEXTE);
    if (a->nb_contradictions == 0)
        DrawText("Aucune pour le moment.", 640, 160, 22, C_GRIS);
    for (int i = 0; i < a->nb_contradictions && i < 7; i++) {
        float y = 150.0f + i * 40.0f;
        DrawTriangle((Vector2){650, y}, (Vector2){634, y + 28}, (Vector2){666, y + 28}, C_ROUGE);
        DrawText("!", 646, (int)y + 7, 20, C_TEXTE);
        DrawText(a->contradictions[i].texte, 685, (int)y + 4, 20,
                 a->contradictions[i].grave ? C_TEXTE : C_ORANGE);
    }

    /* conclusion */
    cadre((Rectangle){40, 450, 540, 180}, (Color){34, 24, 10, 255}, C_OR_CLAIR);
    texte_centre("Conclusion :", 310, 462, 24, C_OR);
    if (visible)
        paragraphe(a->conclusion, (Rectangle){70, 505, 480, 80}, 28, C_OR_CLAIR);
    else
        paragraphe("Conclusion masquee en difficulte Difficile.", (Rectangle){70, 505, 480, 80}, 22, C_GRIS);

    /* suggestions */
    cadre((Rectangle){610, 450, 630, 180}, (Color){16, 13, 18, 255}, C_OR_SOMBRE);
    texte_centre("Questions suggerees", 925, 460, 22, C_TEXTE);
    if (a->nb_suggestions == 0) DrawText("(aucune)", 640, 500, 20, C_GRIS);
    for (int i = 0; i < a->nb_suggestions && i < 5; i++) {
        char lib[140];
        snprintf(lib, sizeof lib, "- %.110s", a->suggestions[i].texte);
        DrawText(lib, 635, 492 + i * 26, 18, C_TEXTE);
    }
}

static void ecran_accusation(void)
{
    fond_jeu();
    titre_ecran("Accusation Finale");
    texte_centre("Qui pensez-vous etre le coupable ?", LARGEUR / 2, 100, 30, C_TEXTE);
    for (int s = 0; s < NB_SUSPECTS; s++) {
        Rectangle r = { 50.0f + s * 240.0f, 160, 210, 290 };
        portrait((Rectangle){r.x, r.y, r.width, 240}, s, ui.accuse_sel == s);
        texte_centre(ui.g.suspects[s].nom, (int)(r.x + r.width / 2), (int)r.y + 250, 26,
                     ui.accuse_sel == s ? C_OR_CLAIR : C_TEXTE);
        if (survol(r) && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) ui.accuse_sel = s;
    }
    char b[80];
    snprintf(b, sizeof b, "Tentatives restantes : %d", ui.g.accusations_restantes);
    texte_centre(b, LARGEUR / 2, 480, 24, C_ROUGE);
    if (bouton((Rectangle){LARGEUR / 2 - 140, 530, 280, 60}, "Accuser", ui.accuse_sel >= 0)) {
        int r = accuser(&ui.g, ui.accuse_sel);
        if (r == 0 && ui.g.etat == PARTIE_EN_COURS) {
            afficher_message("Ce n'est pas le coupable ! Vous perdez une tentative.");
            ui.accuse_sel = -1;
        }
        if (ui.g.etat != PARTIE_EN_COURS) ui.ecran = E_RESULTAT;
    }
}

static void ecran_resultat(void)
{
    fond_jeu();
    titre_ecran("Resultat");
    int victoire = (ui.g.etat == PARTIE_VICTOIRE);
    texte_centre(victoire ? "VICTOIRE !" : "DEFAITE...", LARGEUR / 2, 110, 84,
                 victoire ? C_OR : C_ROUGE);
    texte_centre(victoire ? "Vous avez decouvert le coupable !" : "Le coupable vous a echappe...",
                 LARGEUR / 2, 210, 30, C_TEXTE);
    int c = ui.g.coupable_id;
    portrait((Rectangle){300, 270, 220, 240}, c, 1);
    cadre((Rectangle){560, 270, 420, 240}, (Color){18, 14, 20, 255}, C_OR);
    char b[100];
    snprintf(b, sizeof b, "Coupable : %s", ui.g.suspects[c].nom);
    DrawText(b, 590, 300, 30, C_OR_CLAIR);
    snprintf(b, sizeof b, "Questions posees : %d / %d", ui.g.questions_posees, ui.g.params.max_questions);
    DrawText(b, 590, 370, 22, C_TEXTE);
    int util = ui.g.params.max_accusations - ui.g.accusations_restantes;
    if (victoire) util++;
    snprintf(b, sizeof b, "Accusations : %d / %d", util, ui.g.params.max_accusations);
    DrawText(b, 590, 410, 22, C_TEXTE);
    snprintf(b, sizeof b, "Indices trouves : %d / %d", nb_indices_decouverts(&ui.g), NB_INDICES_PARTIE);
    DrawText(b, 590, 450, 22, C_TEXTE);

    if (bouton((Rectangle){380, 580, 240, 56}, "Rejouer", 1)) ui.ecran = E_DIFFICULTE;
    if (bouton((Rectangle){660, 580, 240, 56}, "Menu Principal", 1)) {
        ui.partie_active = 0;
        ui.ecran = E_MENU;
    }
}

/* ====================================================================
   BOUCLE PRINCIPALE (60 FPS, logique IA decouplee du rendu)
   ==================================================================== */

int interface_lancer(void)
{
    memset(&ui, 0, sizeof ui);
    ui.ecran = E_MENU;
    ui.diff = MEDIUM;
    ui.piece_ouverte = -1;
    ui.indice_sel = -1;
    ui.accuse_sel = -1;

    InitWindow(LARGEUR, HAUTEUR, "Suspicion - The AI Detective");
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    while (!WindowShouldClose() && !ui.quitter) {
        BeginDrawing();
        ClearBackground(C_FOND);

        switch (ui.ecran) {
        case E_MENU:         ecran_menu();         break;
        case E_INSTRUCTIONS: ecran_instructions(); break;
        case E_HISTOIRE:     ecran_histoire();     break;
        case E_DIFFICULTE:   ecran_difficulte();   break;
        case E_CARTE:        ecran_carte();        break;
        case E_INDICES:      ecran_indices();      break;
        case E_SUSPECTS:     ecran_suspects();     break;
        case E_INTERRO:      ecran_interro();      break;
        case E_ANALYSE:      ecran_analyse();      break;
        case E_ACCUSATION:   ecran_accusation();   break;
        case E_RESULTAT:     ecran_resultat();     break;
        }

        if (ui.partie_active && ui.ecran >= E_CARTE && ui.ecran <= E_ACCUSATION)
            barre_navigation();

        if (ui.message_timer > 0.0f) {
            ui.message_timer -= GetFrameTime();
            int w = MeasureText(ui.message, 22) + 40;
            Rectangle r = { (LARGEUR - w) / 2.0f, 600, (float)w, 40 };
            DrawRectangleRec(r, (Color){10, 8, 12, 230});
            DrawRectangleLinesEx(r, 2, C_OR);
            texte_centre(ui.message, LARGEUR / 2, 609, 22, C_OR_CLAIR);
        }

        if (IsKeyPressed(KEY_ESCAPE)) ui.ecran = E_MENU;
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
