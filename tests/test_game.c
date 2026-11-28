/* Pipe-Addict : le bon tuyau - projet C ING3 2026-2027
 * Equipe : Rayan BARAKET, Rayan IDRISSI, Hugo LAVAL, Amine HAJI (ING3, groupe DU01)
 * Module : Tests du moteur sans fenetre (3000 grilles, echanges, malus, TERMINER).
 * Sources : sujet Pipe-Addict.
 * L'equipe estime a 33 % la part du travail realise avec l'aide de l'IA sur l'ensemble du projet.
 * Outils et contributions : voir docs/SOURCES.md.
 */
#include "game.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static Game straight(void) {
    Game g;
    game_new(&g, 123, 2);
    g.entryRow = 2;
    g.exitRow = 2;
    for (int y = 0; y < g.size; y++)
        for (int x = 0; x < g.size; x++)
            g.initial[y][x] = PIPE_H;
    g.initialExchange = PIPE_V;
    game_restart(&g);
    return g;
}
int main(void) {
    for (unsigned seed = 1; seed <= 1000; seed++)
        for (int d = 0; d < 3; d++) {
            Game g;
            game_new(&g, seed, d);
            assert(g.initialVerified);
            assert(game_check_solution(&g));
            int traps = 0;
            int original[8] = {0}, solved[8] = {0};
            for (int y = 0; y < g.size; y++)
                for (int x = 0; x < g.size; x++) {
                    original[g.initial[y][x]]++;
                    solved[g.solution[y][x]]++;
                    assert(!g.cells[y][x].revealed);
                    if (g.cells[y][x].piece >= SHOCK)
                        traps++;
                }
            assert(g.size == game_difficulty(d)->size);
            assert(traps == game_difficulty(d)->traps);
            assert(g.interval == game_difficulty(d)->secondsPerCell);
            assert(!game_click(&g, g.size, 0));
            if (d == 0)
                assert(g.initialExchange == g.solution[g.entryRow][0]);
            assert(!memcmp(original, solved, sizeof(original)));
            // Reconstruire effectivement la solution avec la reserve, sans rotation.
            for (int y = 0; y < g.size; y++)
                for (int x = 0; x < g.size; x++)
                    assert(game_click(&g, x, y));
            for (int pos = 0; pos < g.size * g.size; pos++) {
                int y = pos / g.size, x = pos % g.size;
                Piece wanted = g.solution[y][x];
                if (wanted >= SHOCK || g.cells[y][x].piece == wanted)
                    continue;
                if (g.exchange != wanted) {
                    int found = -1;
                    for (int j = pos + 1; j < g.size * g.size; j++)
                        if (g.cells[j / g.size][j % g.size].piece == wanted) {
                            found = j;
                            break;
                        }
                    assert(found >= 0);
                    assert(game_click(&g, found % g.size, found / g.size));
                }
                assert(game_click(&g, x, y));
                assert(g.cells[y][x].piece == wanted);
            }
            for (int y = 0; y < g.size; y++)
                for (int x = 0; x < g.size; x++)
                    assert(g.cells[y][x].piece == g.solution[y][x]);
            for (int tick = 0; tick < 2000 && g.phase != VICTORY && g.phase != DEFEAT; tick++)
                game_update(&g, .1f);
            assert(g.phase == VICTORY);
        }
    Game g = straight();
    assert(game_click(&g, 1, 1));
    assert(g.cells[1][1].revealed);
    assert(g.cells[1][1].piece == PIPE_H);
    assert(game_click(&g, 1, 1));
    assert(g.cells[1][1].piece == PIPE_V);
    assert(g.exchange == PIPE_H);
    assert(!game_click(&g, -1, 0));
    game_restart(&g);
    assert(g.exchange == PIPE_V);
    assert(g.cells[1][1].piece == PIPE_H);
    assert(!g.cells[1][1].revealed);
    game_update(&g, 4.99f);
    assert(g.phase == COUNTDOWN);
    game_update(&g, .02f);
    assert(g.phase == FLOWING && g.x == 0 && g.y == 2);
    assert(!game_click(&g, 0, 2));
    for (int i = 0; i < 300; i++) {
        game_update(&g, .1f);
    }
    assert(g.phase == VICTORY);
    g = straight();
    g.cells[2][0].piece = PIPE_V;
    game_update(&g, 5);
    assert(g.phase == DEFEAT);
    g = straight();
    g.cells[2][0].piece = SHOCK;
    assert(game_click(&g, 0, 2));
    assert(!game_click(&g, 0, 2));
    assert(g.phase == COUNTDOWN);
    game_update(&g, 5);
    assert(g.shocks == 1 && g.interval < 3.6f && g.travel == EAST);
    g = straight();
    g.cells[2][1].piece = BOMB;
    game_click(&g, 5, 5);
    game_update(&g, 5);
    game_update(&g, g.interval + .01f);
    assert(g.phase == EXPLOSION);
    assert(!g.cells[5][5].revealed);
    assert(g.cells[5][5].piece == PIPE_H);
    assert(g.cells[2][0].wet && g.cells[2][0].revealed);
    game_update(&g, 4.99f);
    assert(g.phase == EXPLOSION);
    game_update(&g, .02f);
    assert(g.phase == FLOWING && g.travel == EAST);
    g = straight();
    g.exitRow = 1;
    game_update(&g, 5);
    for (int i = 0; i < 300; i++)
        game_update(&g, .1f);
    assert(g.phase == DEFEAT);
    game_demo(&g);
    assert(g.demo);
    assert(!game_click(&g, 1, 1));
    for (int i = 0; i < 2000; i++)
        game_update(&g, .1f);
    assert(g.phase == VICTORY);
    g = straight();
    g.exchange = PIPE_H;
    assert(game_click(&g, 1, 1));
    assert(!game_click(&g, 1, 1));
    assert(g.swaps == 0);
    game_new(&g, 42, 0);
    assert(g.initialVerified && g.proofSwaps > 0);
    Game damaged = g;
    damaged.initial[g.entryRow][0] = BOMB;
    assert(!game_check_solution(&damaged));
    damaged = g;
    damaged.exitRow = g.size;
    assert(!game_check_solution(&damaged));
    g.phase = DEFEAT;
    assert(game_show_solution(&g));
    assert(g.demo && g.seed == 42);
    assert(g.demoPaused);
    for (int y = 0; y < g.size; y++)
        for (int x = 0; x < g.size; x++)
            assert(g.cells[y][x].piece == g.initial[y][x]);
    assert(g.exchange == g.initialExchange && g.swaps == 0);
    while (g.demoBuilding) {
        Game before = g;
        DemoAction action = g.demoActions[g.demoIndex];
        assert(game_demo_step(&g));
        int changed = 0;
        for (int y = 0; y < g.size; y++)
            for (int x = 0; x < g.size; x++)
                if (g.cells[y][x].piece != before.cells[y][x].piece) {
                    changed++;
                    assert(x == action.x && y == action.y);
                }
        assert(changed == 1);
        assert(g.exchange == action.before);
        assert(g.cells[action.y][action.x].piece == action.reserveBefore);
        assert(g.swaps == before.swaps + 1);
    }
    assert(g.swaps == g.proofSwaps);
    for (int tick = 0; tick < 2000 && g.phase != VICTORY; tick++)
        game_update(&g, .1f);
    assert(g.phase == VICTORY);
    game_restart(&g);
    assert(!g.demo && g.initialVerified);
    // Une bombe arrete le flux 5 secondes puis le laisse ressortir en face.
    const int dx[] = {0, 1, 0, -1}, dy[] = {-1, 0, 1, 0};
    for (int direction = 0; direction < 4; direction++) {
        g = straight();
        g.phase = FLOWING;
        g.x = 3;
        g.y = 3;
        g.travel = (Direction)direction;
        g.progress = .999f;
        g.cells[3][3].wet = true;
        g.cells[3][3].revealed = true;
        g.cells[0][0].revealed = true;
        int bx = 3 + dx[direction], by = 3 + dy[direction];
        g.cells[by][bx].piece = BOMB;
        int nx = bx + dx[direction], ny = by + dy[direction];
        g.cells[ny][nx].piece = direction % 2 ? PIPE_H : PIPE_V;
        Piece contents[GRID_SIZE][GRID_SIZE];
        for (int y = 0; y < g.size; y++)
            for (int x = 0; x < g.size; x++)
                contents[y][x] = g.cells[y][x].piece;
        game_update(&g, .02f);
        assert(g.phase == EXPLOSION && g.bombs == 1 && g.progress == 0);
        assert(g.x == bx && g.y == by && g.cells[by][bx].out == (Direction)direction);
        assert(!g.cells[0][0].revealed && g.cells[3][3].revealed && g.cells[by][bx].revealed);
        for (int y = 0; y < g.size; y++)
            for (int x = 0; x < g.size; x++)
                assert(contents[y][x] == g.cells[y][x].piece);
        game_update(&g, 4.9f);
        game_update(&g, .09f);
        assert(g.phase == EXPLOSION && g.x == bx && g.y == by && g.progress == 0);
        game_update(&g, .02f);
        assert(g.phase == FLOWING && g.x == bx && g.y == by);
        game_update(&g, g.interval - .02f);
        assert(g.x == bx && g.y == by);
        game_update(&g, .03f);
        assert(g.x == nx && g.y == ny && g.bombs == 1);
        g.phase = DEFEAT;
        g.progress = 0;
        assert(game_cell_fill(&g, nx, ny) == 1 && game_cell_fill(&g, bx, by) == 1);
    }
    // Bouton TERMINER : victoire instantanee si le chemin est complet.
    g = straight();
    game_update(&g, 1);
    assert(game_finish(&g));
    assert(g.phase == VICTORY);
    assert(g.visited == g.size && g.elapsed < 1.01f);
    for (int x = 0; x < g.size; x++)
        assert(g.cells[g.entryRow][x].wet);
    // ... refuse si le chemin mene a un cul-de-sac, sans modifier la partie.
    g = straight();
    g.cells[2][3].piece = PIPE_V;
    Game before = g;
    assert(!game_finish(&g));
    assert(g.phase == COUNTDOWN && g.visited == 0 && !memcmp(g.cells, before.cells, sizeof(g.cells)));
    // ... traverse une bombe et une decharge sans attendre.
    g = straight();
    g.cells[2][1].piece = BOMB;
    g.cells[2][3].piece = SHOCK;
    game_update(&g, 5.01f);
    assert(game_finish(&g));
    assert(g.phase == VICTORY && g.bombs == 1 && g.shocks == 1);
    // ... inactif apres la fin de partie et pendant la demonstration.
    assert(!game_finish(&g));
    game_demo(&g);
    assert(!game_finish(&g));
    puts("OK : bouton TERMINER (victoire instantanee, refus sur cul-de-sac, malus traverses).");
    puts("OK : 3000 grilles, guide, bombe dans 4 directions, pause stricte de 5 s, reprise et rendu final du "
         "flux.");
    return 0;
}
