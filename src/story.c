/* Pipe-Addict : le bon tuyau - projet C ING3 2026-2027
 * Equipe : Rayan BARAKET, Rayan IDRISSI, Hugo LAVAL, Amine HAJI (ING3, groupe DU01)
 * Module : Tutoriel guide, campagne de trois quartiers, conseils et bilan de defaite.
 * Sources : sujet Pipe-Addict.
 * L'equipe estime a 33 % la part du travail realise avec l'aide de l'IA sur l'ensemble du projet.
 * Outils et contributions : voir docs/SOURCES.md.
 */
#include "story.h"
#include <stdio.h>

const District *story_district(int index) {
    static const District districts[] = {
        {"RUE DES NEONS", "Les enseignes se sont eteintes. Lucy te confie le relais de la rue.",
         "Rallumer les commerces et les enseignes.", "LUCY", 0},
        {"BLOCS RESIDENTIELS",
         "Les logements tournent sur batterie. David attend ton signal pour les reconnecter.",
         "Retablir le courant dans les habitations.", "DAVID", 1},
        {"TOUR CENTRALE",
         "Le coeur du reseau est instable. Rebecca surveille les surtensions et les explosifs.",
         "Reconnecter le reseau principal de la ville.", "REBECCA", 2}};
    return index >= 0 && index < DISTRICT_COUNT ? &districts[index] : NULL;
}
bool story_unlocked(const StoryProgress *p, int index) {
    return index >= 0 && index < 3 && (index == 0 || (p->completedMask & (1 << (index - 1))) != 0);
}
int story_completed_count(const StoryProgress *p) {
    int count = 0;
    for (int i = 0; i < 3; i++)
        if (p->completedMask & (1 << i))
            count++;
    return count;
}
bool story_complete(StoryProgress *p, int index, const Game *g) {
    if (!story_unlocked(p, index) || g->phase != VICTORY || g->demo || g->training ||
        (p->completedMask & (1 << index)))
        return false;
    if (g->difficulty != story_district(index)->difficulty || g->size != game_difficulty(g->difficulty)->size)
        return false;
    p->completedMask |= 1 << index;
    return true;
}

static const int lessonX[] = {0, 0, 1, 1, 1, 1, 2};
static const int lessonY[] = {1, 1, 0, 0, 1, 1, 1};
static void training_focus(Game *g) {
    g->focusX = g->lessonStep < 7 ? lessonX[g->lessonStep] : -1;
    g->focusY = g->lessonStep < 7 ? lessonY[g->lessonStep] : -1;
}
void story_training_start(Game *g) {
    game_new(g, 4102026, 0);
    const Piece initial[3][3] = {
        {SHOCK, PIPE_H, PIPE_H}, {PIPE_V, PIPE_V, PIPE_H}, {PIPE_SW, PIPE_WN, PIPE_ES}};
    const Piece solution[3][3] = {
        {SHOCK, PIPE_V, PIPE_V}, {PIPE_H, PIPE_H, PIPE_H}, {PIPE_SW, PIPE_WN, PIPE_ES}};
    for (int y = 0; y < 3; y++)
        for (int x = 0; x < 3; x++) {
            g->initial[y][x] = initial[y][x];
            g->solution[y][x] = solution[y][x];
        }
    g->entryRow = g->exitRow = 1;
    g->initialExchange = PIPE_H;
    game_restart(g);
    g->initialVerified = game_check_solution(g);
    g->training = true;
    g->lessonStep = 0;
    g->cells[0][0].revealed = true;
    training_focus(g);
    g->message = "LUCY : prends ton temps. Pendant les explications, le fluide attend tes actions.";
}
bool story_training_click(Game *g, int x, int y) {
    if (!g->training || g->lessonStep >= 7)
        return false;
    if (x != lessonX[g->lessonStep] || y != lessonY[g->lessonStep]) {
        g->message = "LUCY : suis d'abord la case jaune. On apprend une action a la fois.";
        return false;
    }
    if (!game_click(g, x, y))
        return false;
    g->lessonStep++;
    training_focus(g);
    return true;
}
bool story_training_launch(Game *g) {
    if (!g->training || g->lessonStep != 7)
        return false;
    g->lessonStep = 8;
    g->countdown = INITIAL_DELAY;
    g->message = "DAVID : circuit pret. Observe le flux et les lumieres de la ville.";
    return true;
}
void story_training_update(Game *g, float dt) {
    if (!g->training || g->lessonStep < 8)
        return;
    game_update(g, dt);
    if (g->phase == VICTORY)
        g->lessonStep = 9;
}
const char *story_training_text(const Game *g) {
    static const char *lines[] = {
        "LUCY : clique une fois sur la case jaune devant IN. Tu reveles son tuyau.",
        "LUCY : ce tuyau vertical bloque l'entree. Reclique pour l'echanger avec la reserve horizontale.",
        "LUCY : revele maintenant la case jaune du haut. On cherche une autre piece horizontale.",
        "LUCY : reclique sur cette piece horizontale pour la recuperer dans la reserve.",
        "LUCY : revele la case centrale. C'est la prochaine partie du chemin.",
        "LUCY : reclique au centre. La reserve y depose le tuyau horizontal, sans le tourner.",
        "LUCY : revele la case jaune devant OUT. Son tuyau horizontal convient deja : garde-le.",
        "REBECCA : l'eclair est fixe et accelere le flux. Notre chemin l'evite. Lance le fluide !",
        "DAVID : le fluide avance seul et verrouille les tuyaux. Regarde les enseignes se rallumer.",
        "LUCY : tu sais reveler, echanger et recuperer une piece ailleurs. La ville t'attend."};
    int step = g->lessonStep;
    return lines[step < 0 ? 0 : step > 9 ? 9 : step];
}
const char *story_failure_advice(const Game *g) {
    static char text[260];
    static const char *sides[] = {"le haut", "la droite", "le bas", "la gauche"};
    if (g->failure == FAIL_CONNECTION) {
        snprintf(text, sizeof(text),
                 "Case L%d C%d : le flux arrive par %s. Ce tuyau n'a pas d'ouverture de ce cote. Recupere "
                 "une piece compatible dans la reserve.",
                 g->failureY + 1, g->failureX + 1, sides[g->failureIn]);
        return text;
    }
    if (g->failure == FAIL_BOUNDARY)
        return "Le tuyau en rouge conduit hors du damier. Seule la sortie OUT est autorisee. Il fallait un "
               "coude pour ramener le flux vers le reseau.";
    if (g->failure == FAIL_LOOP)
        return "Le flux revient sur une case deja remplie. Ce trajet forme une boucle. Refaire permet de "
               "preparer un autre chemin avec les memes pieces.";
    return "Le trajet est interrompu. Refaire restaure le depart ; le guide montre les echanges de cette "
           "grille.";
}
const char *story_tip(const Game *g, int who) {
    static char text[180];
    if (!g)
        return who == 0   ? "Je t'apprends les echanges.\nLance APPRENDRE AVEC LUCY."
               : who == 1 ? "Je suis le retablissement du reseau.\nTrois quartiers attendent ton signal."
                          : "Je surveille les malus.\nSurvole-moi en mission.";
    if (g->training)
        return who == 0   ? "Suis mes instructions et la case jaune.\nLe temps attend pendant la lecon."
               : who == 1 ? "Le flux avance seul apres 5 s.\nLes tuyaux remplis sont verrouilles."
                          : "Eclair : acceleration.\nBombe : masque les cases, pause 5 s.";
    if (g->phase == DEFEAT)
        return who == 0   ? "La case rouge explique la rupture.\nLe bilan te dit quoi corriger."
               : who == 1 ? "Refaire garde la meme disposition.\nTu peux memoriser les pieces."
                          : "Le guide n'ajoute aucune piece.\nTout passe par la reserve.";
    if (g->phase == VICTORY)
        return who == 0   ? "Circuit reussi.\nTu peux passer au quartier suivant."
               : who == 1 ? "Alimentation retablie.\nRegarde les fenetres et les enseignes."
                          : "Pas mal ! Les pieges n'ont pas eu\nle dernier mot.";
    if (who == 2) {
        if (g->phase == EXPLOSION)
            return "Bombe declenchee : rien n'a bouge.\nLes cases sont seulement masquees.";
        if (g->shocks)
            return "Surtension active : le flux va plus vite.\nPrepare les prochaines cases.";
        int nx = g->x, ny = g->y;
        static const int dx[] = {0, 1, 0, -1}, dy[] = {-1, 0, 1, 0};
        if (g->phase == COUNTDOWN) {
            nx = 0;
            ny = g->entryRow;
        } else {
            nx += dx[g->travel];
            ny += dy[g->travel];
        }
        if (nx >= 0 && ny >= 0 && nx < g->size && ny < g->size && g->cells[ny][nx].revealed) {
            if (g->cells[ny][nx].piece == BOMB)
                return "Bombe : cases remasquees,\npuis reprise du flux apres 5 s.";
            if (g->cells[ny][nx].piece == SHOCK)
                return "Decharge devant : passage tout droit,\nmais le flux va accelerer.";
        }
        return "Les malus sont immobiles.\nFais passer le chemin ailleurs.";
    }
    if (who == 1) {
        snprintf(text, sizeof(text), "%d noeuds alimentes, %d echanges.\nTravaille devant le flux.",
                 g->visited, g->swaps);
        return text;
    }
    if (g->phase == COUNTDOWN && g->difficulty == 0)
        return "Revele la case devant IN.\nLa reserve est adaptee a l'entree.";
    if (g->exchange == PIPE_H)
        return "Ta reserve relie gauche et droite.\nCherche une ligne horizontale utile.";
    if (g->exchange == PIPE_V)
        return "Ta reserve relie haut et bas.\nUtilise-la pour monter ou descendre.";
    return "Ce coude garde son orientation.\nRecupere-en un autre si besoin.";
}
