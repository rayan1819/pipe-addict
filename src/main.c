/* Pipe-Addict : le bon tuyau - projet C ING3 2026-2027
 * Equipe : Rayan BARAKET, Rayan IDRISSI, Hugo LAVAL, Amine HAJI (ING3, groupe DU01)
 * Module : Fenetre, boucle evenementielle, ecrans, interactions et profil.
 * Sources : sujet Pipe-Addict, documentation raylib 5.5 (raylib.com/cheatsheet).
 * L'equipe estime a 33 % la part du travail realise avec l'aide de l'IA sur l'ensemble du projet.
 * Outils et contributions : voir docs/SOURCES.md.
 */
#include "game.h"
#include "visuals.h"
#include "story.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static const Color CYAN = {69, 237, 235, 255}, NEON_YELLOW = {250, 231, 62, 255},
                   NEON_PINK = {247, 63, 149, 255}, MUTED = {137, 160, 177, 255};
typedef struct {
    char name[17];
    int wins, losses;
    float best;
    bool reduced, tips;
    StoryProgress progress;
} Profile;
typedef enum { MENU, BOOT, MISSION, MAP } Screen;
static void profile_load(Profile *p) {
    *p = (Profile){.name = "NETRUNNER", .tips = true};
    FILE *f = fopen("profile.txt", "r");
    if (f) {
        char name[17];
        int w, l, r, t;
        float best;
        if (fscanf(f, "%16s %d %d %f %d %d", name, &w, &l, &best, &r, &t) == 6 && w >= 0 && l >= 0 &&
            best >= 0) {
            strcpy(p->name, name);
            p->wins = w;
            p->losses = l;
            p->best = best;
            p->reduced = r != 0;
            p->tips = t != 0;
            int mask = 0, done = 0;
            if (fscanf(f, "%d %d", &mask, &done) == 2 && mask >= 0 && mask <= 7) {
                p->progress.completedMask = mask;
                p->progress.tutorialDone = done != 0;
            }
        }
        fclose(f);
    }
}
static void profile_save(const Profile *p) {
    FILE *f = fopen("profile.txt", "w");
    if (f) {
        fprintf(f, "%s %d %d %.3f %d %d %d %d\n", p->name, p->wins, p->losses, p->best, p->reduced, p->tips,
                p->progress.completedMask, p->progress.tutorialDone);
        fclose(f);
    }
}
static void wrapped(const Art *a, const char *s, float x, float y, int max, float size, Color c) {
    char line[180];
    int n = 0;
    float yy = y;
    while (*s) {
        if (*s == '\n') {
            line[n] = 0;
            text_draw(a, line, x, yy, size, c, true);
            yy += size * 1.5f;
            n = 0;
            s++;
            continue;
        }
        line[n++] = *s++;
        if (n >= max) {
            int split = n;
            while (split > 0 && line[split - 1] != ' ')
                split--;
            if (split == 0)
                split = n;
            char rest[180];
            int count = n - split;
            memcpy(rest, line + split, (size_t)count);
            line[split] = 0;
            text_draw(a, line, x, yy, size, c, true);
            yy += size * 1.5f;
            memcpy(line, rest, (size_t)count);
            n = count;
        }
    }
    line[n] = 0;
    if (n)
        text_draw(a, line, x, yy, size, c, true);
}
static uint32_t next_seed(void) {
    static uint32_t n = 0;
    return (uint32_t)time(NULL) ^ (++n * 2654435761u);
}
static void mission_new(Game *g, int difficulty) {
    game_new(g, next_seed(), difficulty);
}
static void mission_restart(Game *g) {
    if (g->training)
        story_training_start(g);
    else
        game_restart(g);
}
static void screenshot(RenderTexture2D target, const char *path) {
    Image image = LoadImageFromTexture(target.texture);
    ImageFlipVertical(&image);
    ExportImage(image, path);
    UnloadImage(image);
}

static void help_draw(const Art *a, Vector2 m, bool *help) {
    DrawRectangle(0, 0, 1600, 900, Fade(BLACK, .83f));
    neon_panel((Rectangle){320, 145, 960, 610}, CYAN, 1);
    text_draw(a, "BRIEFING / PIPE ADDICT", 365, 180, 37, NEON_YELLOW, false);
    text_draw(a, "MISSION EN PAUSE", 1010, 192, 15, CYAN, true);
    const char *titles[] = {"01  REVELER", "02  ECHANGER", "03  CONNECTER", "04  ANTICIPER"};
    const char *body[] = {"Premier clic : revele une case cachee.",
                          "Clic sur un tuyau visible : echange avec la reserve.",
                          "Relie l'entree a gauche a la sortie a droite.",
                          "Le fluide part apres 5 s et continue sans tes clics."};
    for (int i = 0; i < 4; i++) {
        text_draw(a, titles[i], 365, 248 + i * 67, 19, CYAN, true);
        text_draw(a, body[i], 365, 273 + i * 67, 20, WHITE, false);
    }
    text_draw(a, "DECHARGE  Tout droit et acceleration", 365, 548, 18, NEON_YELLOW, true);
    text_draw(a, "BOMBE     Masquage sans melange, pause de 5 s", 365, 580, 18, NEON_PINK, true);
    text_draw(a, "Six pieces fixes : aucune rotation. Echange via la reserve.", 365, 624, 18, MUTED, false);
    if (neon_button(a, (Rectangle){950, 670, 275, 48}, "RETOUR AU TERMINAL", m, CYAN, true))
        *help = false;
}

static int campaign_draw(const Art *a, const StoryProgress *progress, Vector2 mouse) {
    DrawRectangle(0, 111, 1600, 750, Fade((Color){3, 9, 20, 255}, .83f));
    text_draw(a, "RECONNECTER LA VILLE", 68, 147, 45, NEON_YELLOW, false);
    text_draw(a, "Chaque victoire retablit un quartier et ouvre le suivant.", 70, 210, 23, WHITE, false);
    text_draw(a, TextFormat("%d / 3 QUARTIERS EN LIGNE", story_completed_count(progress)), 1160, 211, 18,
              CYAN, true);
    int chosen = -1;
    for (int i = 0; i < 3; i++) {
        const District *district = story_district(i);
        bool unlocked = story_unlocked(progress, i), done = (progress->completedMask & (1 << i)) != 0;
        float x = 68 + i * 500;
        Color accent = done ? NEON_YELLOW : unlocked ? CYAN : MUTED;
        neon_panel((Rectangle){x, 268, 464, 447}, accent, .97f);
        if (a->cityReady) {
            float w = a->city.width / 3.0f;
            DrawTexturePro(a->city, (Rectangle){i * w, 150, w, 320}, (Rectangle){x + 2, 270, 460, 142},
                           (Vector2){0}, 0, unlocked ? WHITE : Fade(WHITE, .35f));
            DrawRectangleGradientV((int)x + 2, 270, 460, 142, Fade(BLACK, .10f),
                                   Fade((Color){5, 14, 25, 255}, .9f));
        }
        text_draw(a, TextFormat("QUARTIER 0%d", i + 1), x + 23, 287, 15, accent, true);
        text_draw(a,
                  done       ? "ALIMENTATION RETABLIE"
                  : unlocked ? "MISSION DISPONIBLE"
                             : "RECONNECTE LE QUARTIER PRECEDENT",
                  x + 23, 375, unlocked ? 14 : 12, accent, true);
        text_draw(a, district->name, x + 23, 433, 27, unlocked ? WHITE : MUTED, false);
        text_draw(a,
                  TextFormat("%s / %d x %d / CONTACT %s", game_difficulty(i)->name, game_difficulty(i)->size,
                             game_difficulty(i)->size, district->contact),
                  x + 23, 479, 13, CYAN, true);
        wrapped(a, district->brief, x + 23, 520, 36, 17, unlocked ? WHITE : MUTED);
        if (neon_button(a, (Rectangle){x + 23, 646, 418, 45},
                        done       ? "REJOUER CE QUARTIER"
                        : unlocked ? "ACCEPTER LA MISSION"
                                   : "VERROUILLE",
                        unlocked ? mouse : (Vector2){-1, -1}, accent, unlocked && !done))
            chosen = i;
    }
    text_draw(a,
              progress->tutorialDone ? "TUTORIEL LUCY TERMINE"
                                     : "Besoin d'aide ? Le tutoriel de Lucy est disponible depuis le menu.",
              68, 748, 18, CYAN, false);
    if (neon_button(a, (Rectangle){68, 795, 260, 45}, "RETOUR AU MENU", mouse, CYAN, false))
        chosen = -2;
    if (story_completed_count(progress) == 3)
        text_draw(a, "LA VILLE EST RECONNECTEE", 918, 805, 27, NEON_YELLOW, false);
    return chosen;
}

int main(int argc, char **argv) {
    bool smoke = false, captureMenu = false, captureGame = false, captureMap = false, captureTraining = false,
         captureDefeat = false, captureVictory = false, captureBomb = false, captureSpent = false;
    int captureLevel = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--smoke"))
            smoke = true;
        if (!strcmp(argv[i], "--capture-menu"))
            captureMenu = true;
        if (!strcmp(argv[i], "--capture-game"))
            captureGame = true;
        if (!strcmp(argv[i], "--capture-map"))
            captureMap = true;
        if (!strcmp(argv[i], "--capture-tutorial"))
            captureTraining = true;
        if (!strcmp(argv[i], "--capture-defeat"))
            captureDefeat = true;
        if (!strcmp(argv[i], "--capture-victory"))
            captureVictory = true;
        if (!strcmp(argv[i], "--capture-bomb"))
            captureBomb = true;
        if (!strcmp(argv[i], "--capture-spent"))
            captureSpent = true;
        if (!strcmp(argv[i], "--level") && i + 1 < argc)
            captureLevel = atoi(argv[++i]);
    }
    bool automated = smoke || captureMenu || captureGame || captureMap || captureTraining || captureDefeat ||
                     captureVictory || captureBomb || captureSpent;
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT | (automated ? FLAG_WINDOW_HIDDEN : 0));
    InitWindow(1440, 810, "PIPE ADDICT // NEON CIRCUIT 1.0");
    SetWindowMinSize(1000, 563);
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);
    Art art;
    art_load(&art);
    RenderTexture2D target = LoadRenderTexture(VIEW_W, VIEW_H);
    SetTextureFilter(target.texture, TEXTURE_FILTER_BILINEAR);
    Profile profile;
    profile_load(&profile);
    Game game;
    mission_new(&game, 0);
    Screen screen = captureMap ? MAP
                    : captureGame || smoke || captureTraining || captureDefeat || captureVictory ||
                            captureBomb || captureSpent
                        ? MISSION
                        : MENU;
    int activeDistrict = -1, pendingDistrict = -1;
    float cityPower = .05f;
    if (screen == MISSION) {
        game_new(&game, 20261102, captureLevel);
        if (captureBomb || captureSpent) {
            game.entryRow = game.exitRow = game.y = 1;
            for (int y = 0; y < game.size; y++)
                for (int x = 0; x < game.size; x++) {
                    game.cells[y][x].piece = PIPE_H;
                    game.cells[y][x].revealed = true;
                }
            game.cells[1][1].piece = BOMB;
            if (captureSpent)
                game.cells[1][2].piece = PIPE_V;
            game_update(&game, 5);
            game_update(&game, game.interval + .01f);
            if (captureSpent) {
                game_update(&game, 5.01f);
                game_update(&game, game.interval + .01f);
            }
        } else if (captureTraining)
            story_training_start(&game);
        else if (captureDefeat) {
            game.cells[game.entryRow][0].piece = PIPE_V;
            game_update(&game, 5);
        } else {
            game_show_solution(&game);
            while (game.demoBuilding)
                game_demo_step(&game);
            if (captureVictory) {
                for (int i = 0; i < 2000 && game.phase != VICTORY; i++)
                    game_update(&game, .1f);
                activeDistrict = 0;
                profile.progress.completedMask = 1;
            } else {
                game.demoPaused = false;
                game_update(&game, 5.5f);
            }
        }
    }
    bool quit = false, help = false, options = false, hasMission = false, recorded = false, editName = false;
    int difficulty = 0, frames = 0;
    float t = 0, boot = 0;
    while (!quit && !WindowShouldClose()) {
        float dt = automated ? 1.0f / 60 : GetFrameTime();
        if (dt > .25f)
            dt = .25f;
        t += dt;
        frames++;
        float scale = fminf((float)GetScreenWidth() / VIEW_W, (float)GetScreenHeight() / VIEW_H);
        float offsetX = (GetScreenWidth() - VIEW_W * scale) / 2,
              offsetY = (GetScreenHeight() - VIEW_H * scale) / 2;
        Vector2 mp = GetMousePosition(), mouse = {(mp.x - offsetX) / scale, (mp.y - offsetY) / scale};
        SetMouseCursor(MOUSE_CURSOR_DEFAULT);
        bool pressed[512] = {false};
        for (int key = GetKeyPressed(); key; key = GetKeyPressed())
            if (key > 0 && key < 512)
                pressed[key] = true;
        if (pressed[KEY_F1])
            help = !help;
        if (pressed[KEY_M]) {
            profile.reduced = !profile.reduced;
            profile_save(&profile);
        }
        if (pressed[KEY_ESCAPE]) {
            if (help)
                help = false;
            else if (options) {
                options = false;
                editName = false;
                profile_save(&profile);
            } else if (screen != MENU)
                screen = MENU;
        }
        if (screen == BOOT && !help) {
            boot += dt;
            if (boot >= 2.6f) {
                mission_new(&game, difficulty);
                activeDistrict = pendingDistrict;
                screen = MISSION;
                hasMission = true;
                recorded = false;
            }
        }
        if (screen == MISSION && !help && !options) {
            if (pressed[KEY_R]) {
                mission_restart(&game);
                recorded = false;
            }
            if (pressed[KEY_N]) {
                if (game.training)
                    story_training_start(&game);
                else
                    mission_new(&game, activeDistrict >= 0 ? activeDistrict : difficulty);
                recorded = false;
            }
            Rectangle b = grid_bounds(&game);
            float tile = b.width / game.size;
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mouse, b)) {
                int x = (int)((mouse.x - b.x) / tile), y = (int)((mouse.y - b.y) / tile);
                if (game.training)
                    story_training_click(&game, x, y);
                else
                    game_click(&game, x, y);
            }
            if (pressed[KEY_T])
                game_finish(&game);
            if (game.demoBuilding && pressed[KEY_SPACE])
                game_demo_step(&game);
            if (game.training)
                story_training_update(&game, dt);
            else
                game_update(&game, dt);
            if (!recorded && !game.demo && (game.phase == VICTORY || game.phase == DEFEAT)) {
                if (game.training) {
                    if (game.phase == VICTORY)
                        profile.progress.tutorialDone = true;
                } else {
                    if (game.phase == VICTORY) {
                        profile.wins++;
                        if (profile.best == 0 || game.elapsed < profile.best)
                            profile.best = game.elapsed;
                        story_complete(&profile.progress, activeDistrict, &game);
                    } else
                        profile.losses++;
                }
                if (!automated)
                    profile_save(&profile);
                recorded = true;
            }
        }
        BeginTextureMode(target);
        float targetPower = screen == MISSION ? (game.phase == VICTORY  ? 1
                                                 : game.phase == DEFEAT ? .03f
                                                 : game.visited ? (float)(game.x + 1) / game.size * .85f
                                                                : .04f)
                                              : .05f;
        cityPower += (targetPower - cityPower) * (1 - expf(-dt * 2));
        world_draw(&art, t, mouse, cityPower, profile.reduced, screen == MISSION,
                   profile.progress.completedMask, activeDistrict);
        text_draw(&art, "NC / 06", 53, 34, 17, NEON_YELLOW, true);
        text_draw(&art, "PIPE ADDICT", 53, 60, 32, WHITE, false);
        text_draw(&art, "NIGHT CITY MUNICIPAL GRID", 1260, 36, 14, CYAN, true);
        text_draw(&art, TextFormat("ID  %s", profile.name), 1260, 59, 16, WHITE, true);
        DrawLine(53, 107, 1547, 107, Fade(CYAN, .28f));
        if (screen == MENU) {
            DrawRectangleGradientH(0, 110, 850, 740, Fade((Color){3, 9, 20, 255}, .97f),
                                   Fade((Color){3, 9, 20, 255}, 0));
            if (art.logoReady)
                DrawTexturePro(art.logo, (Rectangle){0, 0, (float)art.logo.width, (float)art.logo.height},
                               (Rectangle){55, 143, 520, 347}, (Vector2){0}, 0, WHITE);
            else {
                text_draw(&art, "PIPE", 76, 200, 123, NEON_YELLOW, false);
                text_draw(&art, "ADDICT", 76, 309, 123, WHITE, false);
                text_draw(&art, "NEON CIRCUIT", 84, 442, 24, NEON_PINK, true);
            }
            text_draw(&art, "Le quartier s'eteint. A toi de le reconnecter.", 84, 511, 23,
                      (Color){209, 224, 231, 255}, false);
            text_draw(&art, "DIFFICULTE", 84, 545, 14, MUTED, true);
            for (int i = 0; i < 3; i++) {
                Rectangle r = {84 + i * 139, 571, 126, 40};
                if (neon_button(&art, r, game_difficulty(i)->name,
                                help || options ? (Vector2){-1, -1} : mouse,
                                difficulty == i ? NEON_YELLOW : CYAN, difficulty == i))
                    difficulty = i;
            }
            const DifficultyConfig *level = game_difficulty(difficulty);
            text_draw(&art,
                      TextFormat("%d x %d / %.1f s par case / %d malus", level->size, level->size,
                                 level->secondsPerCell, level->traps),
                      84, 615, 12, MUTED, true);
            Vector2 active = help || options ? (Vector2){-1, -1} : mouse;
            if (neon_button(&art, (Rectangle){84, 632, 404, 61},
                            hasMission ? "NOUVELLE MISSION" : "OUVRIR LA CONNEXION", active, NEON_YELLOW,
                            true)) {
                pendingDistrict = -1;
                screen = BOOT;
                boot = 0;
            }
            if (neon_button(&art, (Rectangle){510, 632, 250, 61}, "CAMPAGNE", active, CYAN, false))
                screen = MAP;
            if (neon_button(&art, (Rectangle){510, 708, 250, 47},
                            profile.progress.tutorialDone ? "REVOIR LE TUTORIEL" : "APPRENDRE AVEC LUCY",
                            active, CYAN, false)) {
                story_training_start(&game);
                screen = MISSION;
                activeDistrict = -1;
                hasMission = true;
                recorded = false;
            }
            text_draw(&art,
                      TextFormat("%d / 3 QUARTIERS RECONNECTES", story_completed_count(&profile.progress)),
                      510, 781, 13, CYAN, true);
            if (neon_button(&art, (Rectangle){84, 708, 194, 47}, hasMission ? "REPRENDRE" : "DEMO DU CIRCUIT",
                            active, CYAN, false)) {
                if (!hasMission) {
                    game_demo(&game);
                    activeDistrict = -1;
                    recorded = false;
                }
                screen = MISSION;
            }
            if (neon_button(&art, (Rectangle){294, 708, 194, 47}, "PARAMETRES", active, CYAN, false))
                options = true;
            if (neon_button(&art, (Rectangle){84, 771, 194, 42}, "BRIEFING / F1", active, CYAN, false))
                help = true;
            if (neon_button(&art, (Rectangle){294, 771, 194, 42}, "QUITTER", active, NEON_PINK, false))
                quit = true;
            crew_draw(&art, NULL, t, mouse, false, profile.reduced, profile.tips);
            text_draw(&art, TextFormat("%02d MISSIONS REUSSIES    %02d ECHECS", profile.wins, profile.losses),
                      914, 852, 15, MUTED, true);
        } else if (screen == MAP) {
            int chosen = campaign_draw(&art, &profile.progress, help ? (Vector2){-1, -1} : mouse);
            if (chosen >= 0) {
                difficulty = story_district(chosen)->difficulty;
                pendingDistrict = chosen;
                screen = BOOT;
                boot = 0;
            }
            if (chosen == -2)
                screen = MENU;
        } else if (screen == BOOT) {
            DrawRectangle(0, 110, 1600, 725, Fade((Color){3, 9, 20, 255}, .80f));
            neon_panel((Rectangle){345, 254, 910, 366}, CYAN, .98f);
            text_draw(&art, "AUTHENTIFICATION", 391, 292, 40, NEON_YELLOW, false);
            const District *district = story_district(pendingDistrict);
            const char *logs[] = {
                "> Identite netrunner verifiee.", district ? district->name : "> Canal chiffre etabli.",
                district ? district->brief : "> Localisation du transformateur...",
                district ? district->objective : "> Objectif : retablir l'alimentation du quartier."};
            for (int i = 0; i < 4; i++)
                if (boot > i * .55f)
                    wrapped(&art, logs[i], 392, 358 + i * 45, 70, 16, i == 3 ? WHITE : CYAN);
            DrawRectangle(392, 559, 812, 5, (Color){24, 42, 55, 255});
            DrawRectangle(392, 559, (int)(812 * fminf(boot / 2.6f, 1)), 5, NEON_YELLOW);
        } else {
            Vector2 active = help || options ? (Vector2){-1, -1} : mouse;
            neon_panel((Rectangle){53, 143, 425, 290}, CYAN, .89f);
            text_draw(&art,
                      game.training         ? "LUCY / ENTRAINEMENT"
                      : game.demoBuilding   ? "GUIDE / ECHANGES"
                      : game.demo           ? "OBSERVATION DU RESEAU"
                      : activeDistrict >= 0 ? story_district(activeDistrict)->name
                                            : "CONTRAT / BLACKOUT",
                      76, 164, 24, NEON_YELLOW, false);
            text_draw(&art,
                      TextFormat("%s / GRILLE %d x %d", game_difficulty(game.difficulty)->name, game.size,
                                 game.size),
                      76, 204, 15, CYAN, true);
            wrapped(&art,
                    game.training ? "Apprends a reveler et echanger. Les cases jaunes guident tes actions."
                    : activeDistrict >= 0 ? story_district(activeDistrict)->objective
                                          : "Relie la source au relais. Le quartier attend ton signal.",
                    76, 237, 34, 17, WHITE);
            text_draw(&art, "RESERVE / ECHANGE", 190, 323, 16, CYAN, true);
            text_draw(&art, game_piece_name(game.exchange), 190, 349, 13, NEON_YELLOW, true);
            text_draw(&art, "1 clic : reveler", 190, 373, 16, MUTED, true);
            text_draw(&art, "2e clic : echanger", 190, 397, 16, MUTED, true);
            neon_panel((Rectangle){76, 316, 91, 91}, NEON_YELLOW, .95f);
            pipe_draw(&art, (Rectangle){85, 325, 73, 73}, game.exchange, false, WEST, EAST, 0, t);
            if (game.feedbackTime > 0)
                DrawRectangleLinesEx((Rectangle){73, 313, 97, 97}, 3,
                                     Fade(NEON_YELLOW, game.feedbackTime / .65f));
            text_draw(&art,
                      game.demoBuilding ? (game.demoIndex == 0 ? "DEPART ORIGINAL / AUCUN ECHANGE"
                                                               : "RECONSTRUCTION PAR ECHANGES")
                      : game.demo       ? "SOLUTION : OBSERVE LE FLUX"
                                        : "6 PIECES FIXES / SANS ROTATION",
                      76, 448, 14, NEON_YELLOW, true);
            grid_draw(&art, &game, mouse, t);
            neon_panel((Rectangle){1192, 143, 355, 224}, CYAN, .94f);
            text_draw(&art, "ETAT DU FLUX", 1207, 153, 15, MUTED, true);
            const char *state = game.training && game.lessonStep < 8 ? "LECON EN COURS"
                                : game.demoBuilding                  ? "GUIDE PAS A PAS"
                                : game.phase == COUNTDOWN            ? "AMORCAGE"
                                : game.phase == EXPLOSION            ? "EXPLOSION / PAUSE"
                                : game.phase == VICTORY              ? "EN LIGNE"
                                : game.phase == DEFEAT               ? "HORS LIGNE"
                                                                     : "SOUS TENSION";
            text_draw(&art, state, 1207, 184, 29, game.phase == DEFEAT ? NEON_PINK : NEON_YELLOW, false);
            if (game.training) {
                neon_panel((Rectangle){53, 472, 425, 147}, CYAN, .98f);
                text_draw(&art, TextFormat("LECON %d / 9", game.lessonStep < 9 ? game.lessonStep + 1 : 9), 76,
                          482, 16, CYAN, true);
                wrapped(&art, story_training_text(&game), 76, 513, 35, 17, WHITE);
            }
            if (game.demoBuilding) {
                neon_panel((Rectangle){53, 472, 425, 145}, CYAN, .97f);
                text_draw(&art, TextFormat("ETAPE %d / %d", game.demoIndex + 1, game.demoCount), 1207, 231,
                          17, CYAN, true);
                DemoAction next = game.demoActions[game.demoIndex];
                text_draw(&art, TextFormat("CASE : L%d C%d", next.y + 1, next.x + 1), 76, 479, 18, CYAN,
                          true);
                text_draw(&art, "PROCHAIN ECHANGE", 76, 508, 14, MUTED, true);
                text_draw(&art, TextFormat("CASE : %s", game_piece_name(next.reserveBefore)), 76, 534, 13,
                          NEON_YELLOW, true);
                text_draw(&art, TextFormat("RESERVE : %s", game_piece_name(next.before)), 76, 557, 13, CYAN,
                          true);
                text_draw(&art, "ESPACE : ETAPE SUIVANTE", 76, 592, 13, WHITE, true);
            } else
                text_draw(&art, TextFormat("%02d / %02d  NOEUDS", game.visited, game.size * game.size), 1207,
                          231, 17, CYAN, true);
            text_draw(&art, TextFormat("%02d ECHANGES", game.swaps), 1207, 262, 16, MUTED, true);
            text_draw(&art, TextFormat("%.1f s / CASE", game.interval), 1207, 293, 17, MUTED, true);
            text_draw(
                &art,
                TextFormat("VILLE : %d / 3 QUARTIERS EN LIGNE", story_completed_count(&profile.progress)),
                1207, 326, 12, CYAN, true);
            text_draw(&art,
                      game.training ? "TUTORIEL GUIDE"
                      : activeDistrict >= 0
                          ? TextFormat("CONTACT : %s", story_district(activeDistrict)->contact)
                          : "MISSION LIBRE",
                      1207, 349, 12, MUTED, true);
            crew_draw(&art, &game, t, mouse, true, profile.reduced, profile.tips);
            if (game.training && game.lessonStep < 8) {
                if (game.lessonStep == 7) {
                    if (neon_button(&art, (Rectangle){625, 725, 310, 42}, "LANCER LE FLUIDE", active, CYAN,
                                    true))
                        story_training_launch(&game);
                } else
                    text_draw(&art, "CLIQUE SUR LA CASE JAUNE", 625, 740, 18, CYAN, true);
                if (neon_button(&art, (Rectangle){975, 725, 130, 42}, "MENU", active, NEON_PINK, false))
                    screen = MENU;
            } else if (game.demoBuilding) {
                if (neon_button(&art, (Rectangle){625, 725, 210, 42}, "ETAPE SUIVANTE", active, CYAN, true))
                    game_demo_step(&game);
                if (neon_button(&art, (Rectangle){845, 725, 120, 42}, game.demoPaused ? "AUTO" : "PAUSE",
                                active, CYAN, false))
                    game.demoPaused = !game.demoPaused;
                if (neon_button(&art, (Rectangle){975, 725, 130, 42}, "MENU", active, NEON_PINK, false))
                    screen = MENU;
            } else {
                bool running = !game.demo && !game.training &&
                               (game.phase == COUNTDOWN || game.phase == FLOWING || game.phase == EXPLOSION);
                if (neon_button(&art, (Rectangle){625, 725, 125, 42}, "NOUVEAU", active, CYAN, false)) {
                    if (game.training)
                        story_training_start(&game);
                    else
                        mission_new(&game, activeDistrict >= 0 ? activeDistrict : difficulty);
                    recorded = false;
                    hasMission = true;
                }
                if (neon_button(&art, (Rectangle){762, 725, 125, 42}, "REFAIRE", active, CYAN, false)) {
                    mission_restart(&game);
                    recorded = false;
                    hasMission = true;
                }
                if (neon_button(&art, (Rectangle){899, 725, 140, 42}, "TERMINER",
                                running ? active : (Vector2){-1, -1}, NEON_YELLOW, false))
                    game_finish(&game);
                if (neon_button(&art, (Rectangle){1051, 725, 110, 42}, "MENU", active, NEON_PINK, false))
                    screen = MENU;
            }
            neon_panel((Rectangle){53, 819, 1494, 38}, game.phase == DEFEAT ? NEON_PINK : CYAN, .94f);
            text_draw(&art, game.message, 69, 830, 15, game.phase == DEFEAT ? NEON_PINK : CYAN, true);
            if (!game.demoBuilding && !game.training &&
                (game.phase == COUNTDOWN || game.phase == EXPLOSION)) {
                float remaining = game.phase == COUNTDOWN ? game.countdown : game.bombTimer;
                text_draw(&art, TextFormat("%02d", (int)ceilf(remaining)), 76, 535, 62, NEON_YELLOW, false);
                text_draw(&art, game.phase == COUNTDOWN ? "DEPART DU FLUX" : "REPRISE DU FLUX", 76, 604, 14,
                          CYAN, true);
            }
            if (game.phase == VICTORY || game.phase == DEFEAT) {
                neon_panel((Rectangle){53, 470, 425, 317}, game.phase == VICTORY ? NEON_YELLOW : NEON_PINK,
                           .99f);
                text_draw(&art,
                          game.phase == VICTORY ? (game.training ? "TUTORIEL TERMINE" : "QUARTIER RECONNECTE")
                                                : "LUCY / BILAN DE DEFAITE",
                          76, 488, 24, game.phase == VICTORY ? NEON_YELLOW : NEON_PINK, false);
                text_draw(
                    &art,
                    TextFormat("%d noeuds / %d echanges / %.0f s", game.visited, game.swaps, game.elapsed),
                    76, 526, 14, MUTED, true);
                const char *analysis = game.phase == DEFEAT ? story_failure_advice(&game)
                                       : game.training ? "Tu sais maintenant construire un chemin avec la "
                                                         "reserve. Choisis ton premier quartier sur la carte."
                                       : activeDistrict >= 0
                                           ? "Les lumieres de ce quartier sont retablies. Ta progression est "
                                             "enregistree. La carte indique la suite."
                                           : "Le circuit fonctionne. Tu peux maintenant reconnecter les "
                                             "trois quartiers de la campagne.";
                wrapped(&art, analysis, 76, 562, 36, 16, WHITE);
                if (game.phase == DEFEAT) {
                    if (neon_button(&art, (Rectangle){76, 688, 378, 39}, "EXPLIQUER LES ECHANGES", active,
                                    CYAN, false))
                        game_show_solution(&game);
                } else if (neon_button(&art, (Rectangle){76, 688, 378, 39},
                                       game.training ? "CHOISIR MON PREMIER QUARTIER" : "CARTE DES QUARTIERS",
                                       active, CYAN, true))
                    screen = MAP;
                if (neon_button(&art, (Rectangle){76, 739, 180, 36}, "REJOUER", active, CYAN, false)) {
                    mission_restart(&game);
                    recorded = false;
                }
                if (neon_button(&art, (Rectangle){274, 739, 180, 36}, "MENU", active, NEON_PINK, false))
                    screen = MENU;
            }
            if (game.phase == EXPLOSION && !profile.reduced) {
                float flash = fmaxf(0, game.bombTimer - 4.6f) * .5f;
                DrawRectangle(0, 0, 1600, 900, Fade(NEON_PINK, flash));
            }
        }
        if (options) {
            DrawRectangle(0, 0, 1600, 900, Fade(BLACK, .82f));
            neon_panel((Rectangle){440, 190, 720, 510}, CYAN, 1);
            text_draw(&art, "CONFIGURATION DU TERMINAL", 478, 228, 31, NEON_YELLOW, false);
            text_draw(&art, "PSEUDO NETRUNNER", 478, 292, 17, MUTED, true);
            Rectangle input = {478, 324, 640, 51};
            neon_panel(input, editName ? NEON_YELLOW : CYAN, .97f);
            text_draw(&art, profile.name, 495, 337, 23, WHITE, true);
            if (CheckCollisionPointRec(mouse, input) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
                editName = true;
            if (editName) {
                int c = GetCharPressed();
                while (c) {
                    int len = (int)strlen(profile.name);
                    if (len < 16 && ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                                     (c >= '0' && c <= '9') || c == '_')) {
                        profile.name[len] = (char)c;
                        profile.name[len + 1] = 0;
                    }
                    c = GetCharPressed();
                }
                if (pressed[KEY_BACKSPACE] && strlen(profile.name) > 1)
                    profile.name[strlen(profile.name) - 1] = 0;
                if (pressed[KEY_ENTER])
                    editName = false;
            }
            if (neon_button(&art, (Rectangle){478, 403, 640, 49},
                            profile.reduced ? "MOUVEMENTS REDUITS : OUI" : "MOUVEMENTS REDUITS : NON", mouse,
                            CYAN, false))
                profile.reduced = !profile.reduced;
            if (neon_button(&art, (Rectangle){478, 467, 640, 49},
                            profile.tips ? "CONSEILS AU SURVOL : OUI" : "CONSEILS AU SURVOL : NON", mouse,
                            CYAN, false))
                profile.tips = !profile.tips;
            if (neon_button(&art, (Rectangle){798, 610, 320, 48}, "ENREGISTRER", mouse, NEON_YELLOW, true)) {
                options = false;
                editName = false;
                profile_save(&profile);
            }
        }
        if (help)
            help_draw(&art, mouse, &help);
        text_draw(&art, "F1  BRIEFING    T  TERMINER    M  MOUVEMENTS    ECHAP  MENU", 53, 875, 13, MUTED,
                  true);
        text_draw(&art, "PIPE ADDICT / VERSION 1.0", 1285, 875, 12, Fade(CYAN, .6f), true);
        EndTextureMode();
        BeginDrawing();
        ClearBackground(BLACK);
        DrawTexturePro(target.texture, (Rectangle){0, 0, VIEW_W, -VIEW_H},
                       (Rectangle){offsetX, offsetY, VIEW_W * scale, VIEW_H * scale}, (Vector2){0}, 0, WHITE);
        EndDrawing();
        if (pressed[KEY_F12])
            screenshot(target, "bin/capture.png");
        if (automated && frames == 60) {
            screenshot(target, captureMenu       ? "bin/preview-menu.png"
                               : captureMap      ? "bin/preview-campagne.png"
                               : captureTraining ? "bin/preview-tutoriel.png"
                               : captureDefeat   ? "bin/preview-bilan.png"
                               : captureVictory  ? "bin/preview-victoire.png"
                               : captureBomb     ? "bin/preview-bombe.png"
                               : captureSpent    ? "bin/preview-bombe-off.png"
                                                 : "bin/preview-game.png");
            if (smoke) {
                mouse = (Vector2){320, 650};
                screenshot(target, "bin/smoke.png");
            }
            break;
        }
    }
    if (!automated)
        profile_save(&profile);
    UnloadRenderTexture(target);
    art_unload(&art);
    CloseWindow();
    return 0;
}
