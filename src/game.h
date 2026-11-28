/* Pipe-Addict - interface du moteur (types, etat de la partie, fonctions).
 * Equipe : Rayan BARAKET, Rayan IDRISSI, Hugo LAVAL, Amine HAJI. */
#ifndef PIPE_GAME_H
#define PIPE_GAME_H
#include <stdbool.h>
#include <stdint.h>

#define GRID_SIZE     6 // Capacite maximale ; Game.size est la taille active.
#define INITIAL_DELAY 5.0f
typedef struct {
    const char *name;
    int size, traps;
    float secondsPerCell;
} DifficultyConfig;
typedef enum { NORTH, EAST, SOUTH, WEST } Direction;
typedef enum { PIPE_H, PIPE_V, PIPE_NE, PIPE_ES, PIPE_SW, PIPE_WN, SHOCK, BOMB } Piece;
typedef enum { COUNTDOWN, FLOWING, EXPLOSION, VICTORY, DEFEAT } Phase;
typedef enum { FAIL_NONE, FAIL_CONNECTION, FAIL_BOUNDARY, FAIL_LOOP } Failure;
typedef struct {
    Piece piece;
    bool revealed, wet;
    Direction in, out;
} Cell;
typedef struct {
    int x, y;
    Piece before, reserveBefore;
} DemoAction;
#define MAX_DEMO_ACTIONS 72
typedef struct {
    Cell cells[GRID_SIZE][GRID_SIZE];
    Piece initial[GRID_SIZE][GRID_SIZE], solution[GRID_SIZE][GRID_SIZE];
    Piece exchange, initialExchange;
    int entryRow, exitRow, x, y, size, difficulty, swaps, reveals, visited, shocks, bombs;
    Direction travel;
    Phase phase;
    float countdown, progress, interval, elapsed, bombTimer;
    uint32_t seed;
    int changedX, changedY;
    float feedbackTime;
    bool demo, initialVerified;
    int proofSwaps;
    DemoAction demoActions[MAX_DEMO_ACTIONS];
    int demoCount, demoIndex;
    float demoTimer;
    bool demoBuilding, demoPaused;
    bool training;
    int lessonStep, focusX, focusY, failureX, failureY;
    Direction failureIn;
    Failure failure;
    const char *message;
} Game;

unsigned game_ports(Piece piece);
const DifficultyConfig *game_difficulty(int difficulty);
const char *game_piece_name(Piece piece);
Direction game_opposite(Direction direction);
void game_new(Game *game, uint32_t seed, int difficulty);
void game_restart(Game *game);
void game_demo(Game *game);
bool game_click(Game *game, int x, int y);
bool game_show_solution(Game *game);
bool game_demo_step(Game *game);
void game_update(Game *game, float dt);
bool game_finish(Game *game);
bool game_check_solution(const Game *game);
float game_cell_fill(const Game *game, int x, int y);
#endif
