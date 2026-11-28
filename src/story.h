/* Pipe-Addict - interface du tutoriel et de la campagne.
 * Equipe : Rayan BARAKET, Rayan IDRISSI, Hugo LAVAL, Amine HAJI. */
#ifndef NEON_STORY_H
#define NEON_STORY_H
#include "game.h"
#define DISTRICT_COUNT 3
typedef struct {
    int completedMask;
    bool tutorialDone;
} StoryProgress;
typedef struct {
    const char *name, *brief, *objective, *contact;
    int difficulty;
} District;
const District *story_district(int index);
bool story_unlocked(const StoryProgress *progress, int index);
int story_completed_count(const StoryProgress *progress);
bool story_complete(StoryProgress *progress, int index, const Game *game);
void story_training_start(Game *game);
bool story_training_click(Game *game, int x, int y);
bool story_training_launch(Game *game);
void story_training_update(Game *game, float dt);
const char *story_training_text(const Game *game);
const char *story_tip(const Game *game, int character);
const char *story_failure_advice(const Game *game);
#endif
