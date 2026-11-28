/* Pipe-Addict : le bon tuyau - projet C ING3 2026-2027
 * Equipe : Rayan BARAKET, Rayan IDRISSI, Hugo LAVAL, Amine HAJI (ING3, groupe DU01)
 * Module : Tests du tutoriel, des deblocages de quartiers et du diagnostic d'echec.
 * Sources : sujet Pipe-Addict.
 * L'equipe estime a 33 % la part du travail realise avec l'aide de l'IA sur l'ensemble du projet.
 * Outils et contributions : voir docs/SOURCES.md.
 */
#include "story.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void) {
    StoryProgress progress = {0};
    Game g;
    game_new(&g, 42, 0);
    assert(story_unlocked(&progress, 0));
    assert(!story_unlocked(&progress, 1));
    assert(!story_unlocked(&progress, 2));
    assert(!story_unlocked(&progress, -1));
    assert(story_district(3) == NULL);
    assert(!story_complete(&progress, 0, &g));
    g.phase = VICTORY;
    g.demo = true;
    assert(!story_complete(&progress, 0, &g));
    g.demo = false;
    assert(!story_complete(&progress, 1, &g));
    assert(story_complete(&progress, 0, &g));
    assert(story_unlocked(&progress, 1));
    assert(!story_unlocked(&progress, 2));
    assert(!story_complete(&progress, 0, &g));
    assert(!story_complete(&progress, 1, &g));
    game_new(&g, 43, 1);
    g.phase = VICTORY;
    assert(story_complete(&progress, 1, &g));
    game_new(&g, 44, 2);
    g.phase = VICTORY;
    assert(story_complete(&progress, 2, &g));
    assert(story_completed_count(&progress) == 3);
    story_training_start(&g);
    assert(g.training && g.initialVerified && game_check_solution(&g));
    assert(!story_training_click(&g, 2, 2));
    assert(g.lessonStep == 0 && !g.cells[2][2].revealed);
    story_training_update(&g, 100);
    assert(g.countdown == 5 && g.visited == 0);
    const int xs[] = {0, 0, 1, 1, 1, 1, 2}, ys[] = {1, 1, 0, 0, 1, 1, 1};
    for (int i = 0; i < 7; i++) {
        assert(g.focusX == xs[i] && g.focusY == ys[i]);
        assert(story_training_click(&g, xs[i], ys[i]));
        assert(g.lessonStep == i + 1);
    }
    assert(g.swaps == 3);
    for (int x = 0; x < 3; x++)
        assert(g.cells[1][x].piece == PIPE_H);
    story_training_update(&g, 100);
    assert(g.phase == COUNTDOWN && g.visited == 0);
    assert(story_training_launch(&g));
    assert(!story_training_launch(&g));
    for (int i = 0; i < 1000 && g.phase != VICTORY; i++)
        story_training_update(&g, .1f);
    assert(g.phase == VICTORY && g.lessonStep == 9);
    StoryProgress clean = {0};
    assert(!story_complete(&clean, 0, &g));
    game_new(&g, 7, 0);
    g.cells[g.entryRow][0].piece = PIPE_V;
    game_update(&g, 5);
    assert(g.failure == FAIL_CONNECTION && g.failureX == 0 && g.failureY == g.entryRow &&
           g.cells[g.entryRow][0].revealed);
    assert(strstr(story_failure_advice(&g), "gauche"));
    assert(strstr(story_tip(&g, 0), "rouge"));
    game_restart(&g);
    assert(g.failure == FAIL_NONE);
    story_training_start(&g);
    for (int i = 0; i < 7; i++)
        assert(story_training_click(&g, xs[i], ys[i]));
    assert(story_training_launch(&g));
    g.exitRow = 2;
    for (int i = 0; i < 1000 && g.phase != DEFEAT; i++)
        story_training_update(&g, .1f);
    assert(g.phase == DEFEAT && g.failure == FAIL_BOUNDARY && g.failureX == 2 && g.failureY == 1);
    assert(strstr(story_failure_advice(&g), "hors du damier"));
    puts("OK : tutoriel interactif, temps suspendu, progression des 3 quartiers, refus des demos et "
         "diagnostic d'echec.");
    return 0;
}
