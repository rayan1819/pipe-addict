/* Pipe-Addict : le bon tuyau - projet C ING3 2026-2027
 * Equipe : Rayan BARAKET, Rayan IDRISSI, Hugo LAVAL, Amine HAJI (ING3, groupe DU01)
 * Module : Moteur du jeu : generation verifiee du damier, echanges, ecoulement
 *          du fluide, malus et bouton TERMINER. Aucune dependance graphique.
 * Sources : sujet Pipe-Addict (F. Ravaut, J.-P. Segado, 2026-2027).
 * L'equipe estime a 33 % la part du travail realise avec l'aide de l'IA sur l'ensemble du projet.
 * Outils et contributions : voir docs/SOURCES.md.
 */
#include "game.h"
#include <string.h>

static uint32_t random_next(uint32_t *state) {
    uint32_t x = *state ? *state : 0x6e656f6eu;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return *state = x;
}
static int random_int(uint32_t *state, int n) {
    return (int)(random_next(state) % (unsigned)n);
}
static int clamp_int(int v, int lo, int hi) {
    return v < lo ? lo : v > hi ? hi : v;
}
const DifficultyConfig *game_difficulty(int level) {
    static const DifficultyConfig levels[] = {
        {"FACILE", 3, 1, 7.0f}, {"NORMAL", 4, 2, 4.5f}, {"DIFFICILE", 6, 6, 2.7f}};
    return &levels[clamp_int(level, 0, 2)];
}
Direction game_opposite(Direction d) {
    return (Direction)((d + 2) % 4);
}
unsigned game_ports(Piece p) {
    static const unsigned ports[] = {10, 5, 3, 6, 12, 9, 15, 15};
    return p >= PIPE_H && p <= BOMB ? ports[p] : 0;
}
const char *game_piece_name(Piece p) {
    static const char *names[] = {"DROITE HORIZONTALE",
                                  "DROITE VERTICALE",
                                  "COUDE HAUT / DROITE",
                                  "COUDE DROITE / BAS",
                                  "COUDE BAS / GAUCHE",
                                  "COUDE GAUCHE / HAUT",
                                  "DECHARGE",
                                  "BOMBE"};
    return p >= PIPE_H && p <= BOMB ? names[p] : "INCONNU";
}
static Piece from_ports(unsigned mask) {
    for (int p = PIPE_H; p <= PIPE_WN; ++p)
        if (game_ports((Piece)p) == mask)
            return (Piece)p;
    return PIPE_H;
}

void game_restart(Game *g) {
    for (int y = 0; y < g->size; ++y)
        for (int x = 0; x < g->size; ++x)
            g->cells[y][x] = (Cell){.piece = g->initial[y][x]};
    g->exchange = g->initialExchange;
    g->phase = COUNTDOWN;
    g->countdown = INITIAL_DELAY;
    g->progress = 0;
    g->interval = game_difficulty(g->difficulty)->secondsPerCell;
    g->x = -1;
    g->y = g->entryRow;
    g->travel = EAST;
    g->elapsed = 0;
    g->bombTimer = 0;
    g->swaps = 0;
    g->reveals = 0;
    g->visited = 0;
    g->shocks = 0;
    g->bombs = 0;
    g->demo = false;
    g->feedbackTime = 0;
    g->changedX = -1;
    g->changedY = -1;
    g->demoBuilding = false;
    g->demoPaused = false;
    g->demoCount = 0;
    g->demoIndex = 0;
    g->demoTimer = 0;
    g->training = false;
    g->lessonStep = 0;
    g->focusX = g->focusY = -1;
    g->failure = FAIL_NONE;
    g->failureX = g->failureY = -1;
    g->failureIn = WEST;
    g->message =
        g->difficulty == 0
            ? "FACILE : revele la case devant IN, puis echange avec la reserve pour amorcer le trajet."
            : "Connexion en cours. Revele les cases, prepare ton circuit.";
}

static void generate_candidate(Game *g, uint32_t seed, int difficulty) {
    memset(g, 0, sizeof(*g));
    g->seed = seed;
    g->difficulty = clamp_int(difficulty, 0, 2);
    g->size = game_difficulty(g->difficulty)->size;
    uint32_t rng = seed;
    bool route[GRID_SIZE][GRID_SIZE] = {{false}};
    for (int y = 0; y < g->size; ++y)
        for (int x = 0; x < g->size; ++x)
            g->solution[y][x] = (Piece)random_int(&rng, 6);
    int row = g->entryRow = random_int(&rng, g->size);
    for (int x = 0; x < g->size; ++x) {
        int range = g->difficulty == 2 ? 2 : 1;
        int target = clamp_int(row + random_int(&rng, range * 2 + 1) - range, 0, g->size - 1);
        int step = target > row ? 1 : -1;
        if (target == row) {
            g->solution[row][x] = PIPE_H;
            route[row][x] = true;
        } else {
            Direction vertical = step > 0 ? SOUTH : NORTH;
            g->solution[row][x] = from_ports((1u << WEST) | (1u << vertical));
            route[row][x] = true;
            for (int y = row + step; y != target; y += step) {
                g->solution[y][x] = PIPE_V;
                route[y][x] = true;
            }
            g->solution[target][x] = from_ports((1u << EAST) | (1u << game_opposite(vertical)));
            route[target][x] = true;
        }
        row = target;
    }
    g->exitRow = row;
    int spare[36], count = 0;
    for (int y = 0; y < g->size; ++y)
        for (int x = 0; x < g->size; ++x)
            if (!route[y][x])
                spare[count++] = y * g->size + x;
    for (int i = count - 1; i > 0; --i) {
        int j = random_int(&rng, i + 1), t = spare[i];
        spare[i] = spare[j];
        spare[j] = t;
    }
    int traps = game_difficulty(g->difficulty)->traps;
    if (traps > count)
        traps = count;
    for (int i = 0; i < traps; ++i)
        g->solution[spare[i] / g->size][spare[i] % g->size] = i % 2 ? BOMB : SHOCK;
    memcpy(g->initial, g->solution, sizeof(g->initial));
    // Permuter uniquement les tuyaux conserve une solution sans deplacer les malus.
    int positions[36], n = 0;
    for (int y = 0; y < g->size; ++y)
        for (int x = 0; x < g->size; ++x)
            if (g->initial[y][x] < SHOCK)
                positions[n++] = y * g->size + x;
    for (int i = n - 1; i > 0; --i) {
        int j = random_int(&rng, i + 1), a = positions[i], b = positions[j];
        Piece t = g->initial[a / g->size][a % g->size];
        g->initial[a / g->size][a % g->size] = g->initial[b / g->size][b % g->size];
        g->initial[b / g->size][b % g->size] = t;
    }
    g->initialExchange = g->difficulty == 0 ? g->solution[g->entryRow][0] : (Piece)random_int(&rng, 6);
    game_restart(g);
}

static bool verify_initial(const Game *g, int *proofSwaps);
static bool build_exchange_plan(const Game *g, DemoAction *actions, int *count);

void game_new(Game *g, uint32_t seed, int difficulty) {
    // Aucune grille n'est presentee au joueur sans preuve par echanges.
    for (unsigned attempt = 0; attempt < 64; attempt++) {
        generate_candidate(g, seed + attempt * 2654435761u, difficulty);
        if (verify_initial(g, &g->proofSwaps)) {
            g->initialVerified = true;
            return;
        }
    }
    // Secours deterministe : une ligne droite libre avec les malus hors trajet.
    memset(g, 0, sizeof(*g));
    g->seed = seed;
    g->difficulty = clamp_int(difficulty, 0, 2);
    g->size = game_difficulty(g->difficulty)->size;
    g->entryRow = g->exitRow = (int)(seed % (unsigned)g->size);
    for (int y = 0; y < g->size; y++)
        for (int x = 0; x < g->size; x++)
            g->initial[y][x] = g->solution[y][x] = PIPE_H;
    int count = 0;
    for (int y = 0; y < g->size && count < game_difficulty(g->difficulty)->traps; y++)
        for (int x = 0; x < g->size && count < game_difficulty(g->difficulty)->traps; x++) {
            if (y == g->entryRow)
                continue;
            g->initial[y][x] = g->solution[y][x] = count++ % 2 ? BOMB : SHOCK;
        }
    g->initialExchange = PIPE_H;
    game_restart(g);
    g->initialVerified = verify_initial(g, &g->proofSwaps);
}

bool game_show_solution(Game *g) {
    if (!game_check_solution(g))
        return false;
    game_restart(g);
    for (int y = 0; y < g->size; y++)
        for (int x = 0; x < g->size; x++) {
            g->cells[y][x].revealed = true;
        }
    if (!build_exchange_plan(g, g->demoActions, &g->demoCount))
        return false;
    g->demo = true;
    g->demoBuilding = g->demoCount > 0;
    g->demoPaused = true;
    g->message =
        "DEPART ORIGINAL : cases seulement revelees, aucun tuyau deplace. Clique sur ETAPE SUIVANTE.";
    return true;
}
void game_demo(Game *g) {
    game_new(g, 20261102, 0);
    game_show_solution(g);
    g->demoPaused = false;
}

bool game_click(Game *g, int x, int y) {
    if (x < 0 || y < 0 || x >= g->size || y >= g->size || g->phase == VICTORY || g->phase == DEFEAT ||
        g->demo)
        return false;
    Cell *c = &g->cells[y][x];
    if (c->wet)
        return false;
    if (!c->revealed) {
        c->revealed = true;
        g->reveals++;
        g->message = "Case revelee. Clic gauche : echanger avec la reserve.";
        return true;
    }
    if (c->piece >= SHOCK) {
        g->message = "Malus fixe : impossible a echanger.";
        return false;
    }
    if (c->piece == g->exchange) {
        g->message = "Meme tuyau dans la reserve : aucun echange, compteur inchange.";
        return false;
    }
    Piece p = c->piece;
    c->piece = g->exchange;
    g->exchange = p;
    g->swaps++;
    g->changedX = x;
    g->changedY = y;
    g->feedbackTime = .65f;
    g->message = "Echange effectue : le tuyau retire se trouve maintenant dans la reserve.";
    return true;
}

bool game_demo_step(Game *g) {
    if (!g->demo || !g->demoBuilding || g->demoIndex >= g->demoCount)
        return false;
    DemoAction action = g->demoActions[g->demoIndex];
    if (g->cells[action.y][action.x].piece != action.before || g->exchange != action.reserveBefore) {
        g->demoPaused = true;
        g->message = "Demonstration interrompue : etat different du plan verifie.";
        return false;
    }
    // Appeler exactement la meme interaction que celle du joueur.
    g->demo = false;
    bool changed = game_click(g, action.x, action.y);
    g->demo = true;
    if (!changed)
        return false;
    g->demoIndex++;
    g->message = "Echange effectue. Le cadre jaune indique maintenant la prochaine case a echanger.";
    if (g->demoIndex == g->demoCount) {
        g->demoBuilding = false;
        g->demoPaused = false;
        g->countdown = INITIAL_DELAY;
        g->message = "Circuit construit uniquement par echanges. Le fluide demarre dans 5 secondes.";
    }
    return true;
}

static void lose(Game *g, const char *message) {
    g->phase = DEFEAT;
    g->message = message;
}
static void advance(Game *g) {
    static const int dx[] = {0, 1, 0, -1}, dy[] = {-1, 0, 1, 0};
    int x = g->x + dx[g->travel], y = g->y + dy[g->travel];
    if (x == g->size && y == g->exitRow && g->travel == EAST) {
        g->phase = VICTORY;
        g->message = "Connexion etablie. Le quartier est de nouveau sous tension.";
        return;
    }
    if (x < 0 || y < 0 || x >= g->size || y >= g->size) {
        g->failure = FAIL_BOUNDARY;
        g->failureX = g->x;
        g->failureY = g->y;
        g->failureIn = game_opposite(g->travel);
        lose(g, "Le flux a quitte le reseau. Le quartier reste hors ligne.");
        return;
    }
    Cell *c = &g->cells[y][x];
    Direction in = game_opposite(g->travel);
    if (c->wet) {
        g->failure = FAIL_LOOP;
        g->failureX = x;
        g->failureY = y;
        g->failureIn = in;
        lose(g, "Boucle detectee. Le flux tourne en rond.");
        return;
    }
    if (!(game_ports(c->piece) & (1u << in))) {
        c->revealed = true;
        g->failure = FAIL_CONNECTION;
        g->failureX = x;
        g->failureY = y;
        g->failureIn = in;
        lose(g, "Connexion incompatible. Le flux ne peut pas entrer dans ce tuyau.");
        return;
    }
    g->x = x;
    g->y = y;
    c->revealed = true;
    c->wet = true;
    c->in = in;
    g->visited++;
    if (c->piece >= SHOCK)
        c->out = g->travel;
    else {
        unsigned mask = game_ports(c->piece) & ~(1u << in);
        for (int d = 0; d < 4; ++d)
            if (mask & (1u << d))
                c->out = (Direction)d;
    }
    g->travel = c->out;
    if (c->piece == SHOCK) {
        g->shocks++;
        g->interval *= 0.72f;
        if (g->interval < 0.55f)
            g->interval = 0.55f;
        g->message = "SURTENSION : le fluide accelere. La decharge se traverse tout droit.";
    } else if (c->piece == BOMB) {
        g->bombs++;
        g->phase = EXPLOSION;
        g->bombTimer = 5;
        g->progress = 0;
        for (int yy = 0; yy < g->size; ++yy)
            for (int xx = 0; xx < g->size; ++xx)
                if (!g->cells[yy][xx].wet)
                    g->cells[yy][xx].revealed = false;
        g->message = "EXPLOSION : pieces masquees, positions conservees. Reprise dans 5 secondes.";
    } else
        g->message = "Flux actif. Les cases deja traversees sont verrouillees.";
}

void game_update(Game *g, float dt) {
    if (g->feedbackTime > 0) {
        g->feedbackTime -= dt;
        if (g->feedbackTime < 0)
            g->feedbackTime = 0;
    }
    if (g->demoBuilding) {
        if (!g->demoPaused && dt > 0) {
            g->demoTimer += dt;
            while (g->demoBuilding && g->demoTimer >= 1.1f) {
                g->demoTimer -= 1.1f;
                if (!game_demo_step(g))
                    break;
            }
        }
        return;
    }
    if (dt <= 0 || g->phase == VICTORY || g->phase == DEFEAT)
        return;
    g->elapsed += dt;
    if (g->phase == COUNTDOWN) {
        g->countdown -= dt;
        if (g->countdown <= 0) {
            float rest = -g->countdown;
            g->countdown = 0;
            g->phase = FLOWING;
            advance(g);
            if (g->phase == FLOWING)
                g->progress += rest / g->interval;
        }
    } else if (g->phase == EXPLOSION) {
        g->bombTimer -= dt;
        if (g->bombTimer <= 0) {
            g->bombTimer = 0;
            g->phase = FLOWING;
            g->message = "Reconnexion. Le flux repart tout droit.";
        }
    } else if (g->phase == FLOWING)
        g->progress += dt / g->interval;
    while (g->phase == FLOWING && g->progress >= 1) {
        g->progress -= 1;
        advance(g);
    }
}

/* Bouton TERMINER : si le chemin actuel mene a la sortie, l'ecoulement est
 * acheve instantanement. Le calcul se fait sur une copie : si le fluide
 * finirait dans un cul-de-sac, la partie en cours n'est pas modifiee. */
bool game_finish(Game *g) {
    if (g->demo || g->training || g->demoBuilding)
        return false;
    if (g->phase != COUNTDOWN && g->phase != FLOWING && g->phase != EXPLOSION)
        return false;
    Game copy = *g;
    // Un trajet sans boucle visite au plus size*size cases, plus la sortie.
    for (int step = 0; step <= GRID_SIZE * GRID_SIZE + 1; step++) {
        if (copy.phase == VICTORY || copy.phase == DEFEAT)
            break;
        if (copy.phase == COUNTDOWN)
            copy.countdown = 0;
        if (copy.phase == EXPLOSION)
            copy.bombTimer = 0;
        copy.phase = FLOWING;
        copy.progress = 0;
        advance(&copy);
    }
    if (copy.phase != VICTORY) {
        g->message = "TERMINER impossible : le chemin actuel n'atteint pas encore la sortie.";
        return false;
    }
    float elapsed = g->elapsed;
    *g = copy;
    g->elapsed = elapsed;
    g->message = "TERMINER : ecoulement acheve instantanement jusqu'a la sortie.";
    return true;
}

static bool verify_initial(const Game *g, int *proofSwaps) {
    if (g->size < 3 || g->size > GRID_SIZE || g->size != game_difficulty(g->difficulty)->size)
        return false;
    Game copy = *g;
    int inventory[8] = {0}, target[8] = {0};
    if (g->entryRow < 0 || g->entryRow >= g->size || g->exitRow < 0 || g->exitRow >= g->size)
        return false;
    for (int y = 0; y < g->size; y++)
        for (int x = 0; x < g->size; x++) {
            Piece p = g->initial[y][x], q = g->solution[y][x];
            if (p < PIPE_H || p > BOMB || q < PIPE_H || q > BOMB)
                return false;
            inventory[p]++;
            target[q]++;
            if ((p >= SHOCK || q >= SHOCK) && p != q)
                return false;
        }
    if (memcmp(inventory, target, sizeof(inventory)))
        return false;
    if (g->initialExchange < PIPE_H || g->initialExchange >= SHOCK)
        return false;
    game_restart(&copy);
    for (int y = 0; y < g->size; y++)
        for (int x = 0; x < g->size; x++)
            if (!game_click(&copy, x, y))
                return false;
    for (int position = 0; position < g->size * g->size; position++) {
        int y = position / g->size, x = position % g->size;
        Piece wanted = g->solution[y][x];
        if (wanted >= SHOCK || copy.cells[y][x].piece == wanted)
            continue;
        if (copy.exchange != wanted) {
            int donor = -1;
            for (int j = position + 1; j < g->size * g->size; j++)
                if (copy.cells[j / g->size][j % g->size].piece == wanted) {
                    donor = j;
                    break;
                }
            if (donor < 0 || !game_click(&copy, donor % g->size, donor / g->size))
                return false;
        }
        if (!game_click(&copy, x, y))
            return false;
    }
    if (proofSwaps)
        *proofSwaps = copy.swaps;
    for (int y = 0; y < g->size; y++)
        for (int x = 0; x < g->size; x++)
            if (copy.cells[y][x].piece != g->solution[y][x])
                return false;
    for (int step = 0; step < 2000 && copy.phase != VICTORY && copy.phase != DEFEAT; step++)
        game_update(&copy, .1f);
    return copy.phase == VICTORY;
}
bool game_check_solution(const Game *g) {
    return verify_initial(g, NULL);
}

float game_cell_fill(const Game *g, int x, int y) {
    if (x < 0 || y < 0 || x >= g->size || y >= g->size || !g->cells[y][x].wet)
        return 0;
    if (g->phase == VICTORY || g->phase == DEFEAT || x != g->x || y != g->y)
        return 1;
    return g->progress < 0 ? 0 : g->progress > 1 ? 1 : g->progress;
}

static bool build_exchange_plan(const Game *g, DemoAction *actions, int *count) {
    Game copy = *g;
    game_restart(&copy);
    *count = 0;
    for (int y = 0; y < g->size; y++)
        for (int x = 0; x < g->size; x++)
            copy.cells[y][x].revealed = true;
    for (int pos = 0; pos < g->size * g->size; pos++) {
        int y = pos / g->size, x = pos % g->size;
        Piece wanted = g->solution[y][x];
        if (wanted >= SHOCK || copy.cells[y][x].piece == wanted)
            continue;
        int clicks[2], n = 0;
        if (copy.exchange != wanted) {
            int donor = -1;
            for (int j = pos + 1; j < g->size * g->size; j++)
                if (copy.cells[j / g->size][j % g->size].piece == wanted) {
                    donor = j;
                    break;
                }
            if (donor < 0)
                return false;
            clicks[n++] = donor;
        }
        clicks[n++] = pos;
        for (int i = 0; i < n; i++) {
            int xx = clicks[i] % g->size, yy = clicks[i] / g->size;
            if (*count >= MAX_DEMO_ACTIONS)
                return false;
            actions[(*count)++] = (DemoAction){xx, yy, copy.cells[yy][xx].piece, copy.exchange};
            if (!game_click(&copy, xx, yy))
                return false;
        }
    }
    for (int y = 0; y < g->size; y++)
        for (int x = 0; x < g->size; x++)
            if (copy.cells[y][x].piece != g->solution[y][x])
                return false;
    return true;
}
