/* Pipe-Addict - interface de l'affichage raylib.
 * Equipe : Rayan BARAKET, Rayan IDRISSI, Hugo LAVAL, Amine HAJI. */
#ifndef NEON_VISUALS_H
#define NEON_VISUALS_H
#include "raylib.h"
#include "game.h"
#define VIEW_W 1600
#define VIEW_H 900
typedef struct {
    Texture2D city, crew, logo, tiles, characters[3];
    Font display, mono;
    bool cityReady, crewReady, logoReady, tilesReady, characterReady[3];
    Vector2 characterFeet[3][8];
    float characterHeight[3];
    Shader crewShader;
    bool crewShaderReady;
    Shader cityShader;
    bool cityShaderReady;
} Art;
void art_load(Art *art);
void art_unload(Art *art);
void text_draw(const Art *art, const char *text, float x, float y, float size, Color color, bool mono);
void neon_panel(Rectangle rect, Color accent, float alpha);
bool neon_button(const Art *art, Rectangle r, const char *label, Vector2 mouse, Color accent, bool primary);
void world_draw(const Art *art, float t, Vector2 mouse, float power, bool reducedMotion, bool playing,
                int completedMask, int activeDistrict);
void crew_draw(const Art *art, const Game *game, float t, Vector2 mouse, bool playing, bool reducedMotion,
               bool tips);
void pipe_draw(const Art *art, Rectangle rect, Piece piece, bool wet, Direction in, Direction out,
               float progress, float time);
void grid_draw(const Art *art, const Game *game, Vector2 mouse, float time);
Rectangle grid_bounds(const Game *game);
#endif
