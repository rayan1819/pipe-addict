/* Pipe-Addict : le bon tuyau - projet C ING3 2026-2027
 * Equipe : Rayan BARAKET, Rayan IDRISSI, Hugo LAVAL, Amine HAJI (ING3, groupe DU01)
 * Module : Affichage : decor, effets, personnages, tuyaux, grille et boutons.
 * Sources : documentation raylib 5.5, illustrations generees (voir docs/SOURCES.md).
 * L'equipe estime a 33 % la part du travail realise avec l'aide de l'IA sur l'ensemble du projet.
 * Outils et contributions : voir docs/SOURCES.md.
 */
#include "visuals.h"
#include "story.h"
#include "rlgl.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static const Color CYAN = {69, 237, 235, 255}, NEON_YELLOW = {250, 231, 62, 255},
                   NEON_PINK = {247, 63, 149, 255};
static float clamp01(float x) {
    return x < 0 ? 0 : x > 1 ? 1 : x;
}
static Vector2 lerp2(Vector2 a, Vector2 b, float t) {
    return (Vector2){a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t};
}

void art_load(Art *a) {
    memset(a, 0, sizeof(*a));
    if (FileExists("assets/art/city.png")) {
        a->city = LoadTexture("assets/art/city.png");
        a->cityReady = a->city.id != 0;
        SetTextureFilter(a->city, TEXTURE_FILTER_BILINEAR);
    }
    if (FileExists("assets/art/crew.png")) {
        a->crew = LoadTexture("assets/art/crew.png");
        a->crewReady = a->crew.id != 0;
        SetTextureFilter(a->crew, TEXTURE_FILTER_BILINEAR);
    }
    if (FileExists("assets/art/title-v2.png")) {
        a->logo = LoadTexture("assets/art/title-v2.png");
        a->logoReady = a->logo.id != 0;
        SetTextureFilter(a->logo, TEXTURE_FILTER_BILINEAR);
    }
    if (FileExists("assets/art/tiles-v2.png")) {
        a->tiles = LoadTexture("assets/art/tiles-v2.png");
        a->tilesReady = a->tiles.id != 0;
        SetTextureFilter(a->tiles, TEXTURE_FILTER_BILINEAR);
    }
    if (FileExists("assets/shaders/city.fs")) {
        a->cityShader = LoadShader(NULL, "assets/shaders/city.fs");
        a->cityShaderReady = a->cityShader.id > 0;
    }
    const char *names[] = {"lucy-v2.png", "david-v2.png", "rebecca-v2.png"};
    if (FileExists("assets/shaders/crew.fs")) {
        a->crewShader = LoadShader(NULL, "assets/shaders/crew.fs");
        a->crewShaderReady = a->crewShader.id > 0;
    }
    for (int i = 0; i < 3; i++) {
        const char *path = TextFormat("assets/art/%s", names[i]);
        if (!FileExists(path))
            continue;
        Image atlas = LoadImage(path);
        a->characters[i] = LoadTextureFromImage(atlas);
        a->characterReady[i] = a->characters[i].id != 0;
        SetTextureFilter(a->characters[i], TEXTURE_FILTER_BILINEAR);
        float w = atlas.width / 4.0f, h = atlas.height / 2.0f;
        for (int frame = 0; frame < 8; frame++) {
            Image cell = ImageFromImage(atlas, (Rectangle){(frame % 4) * w, (frame / 4) * h, w, h});
            Rectangle bounds = GetImageAlphaBorder(cell, .5f);
            if (frame == 0)
                a->characterHeight[i] = bounds.height;
            Image feet = ImageFromImage(cell, (Rectangle){0, h * .78f, w, h * .22f});
            Rectangle feetBounds = GetImageAlphaBorder(feet, .5f);
            a->characterFeet[i][frame] =
                (Vector2){feetBounds.x + feetBounds.width / 2, h * .78f + feetBounds.y + feetBounds.height};
            UnloadImage(feet);
            UnloadImage(cell);
        }
        UnloadImage(atlas);
    }
    int codepoints[224];
    for (int i = 0; i < 224; i++)
        codepoints[i] = i + 32;
    a->display = LoadFontEx("assets/fonts/display.ttf", 96, codepoints, 224);
    a->mono = LoadFontEx("assets/fonts/mono.ttf", 36, codepoints, 224);
    SetTextureFilter(a->display.texture, TEXTURE_FILTER_BILINEAR);
    SetTextureFilter(a->mono.texture, TEXTURE_FILTER_BILINEAR);
}
void art_unload(Art *a) {
    if (a->cityReady)
        UnloadTexture(a->city);
    if (a->crewReady)
        UnloadTexture(a->crew);
    if (a->logoReady)
        UnloadTexture(a->logo);
    if (a->tilesReady)
        UnloadTexture(a->tiles);
    if (a->crewShaderReady)
        UnloadShader(a->crewShader);
    if (a->cityShaderReady)
        UnloadShader(a->cityShader);
    for (int i = 0; i < 3; i++)
        if (a->characterReady[i])
            UnloadTexture(a->characters[i]);
    UnloadFont(a->display);
    UnloadFont(a->mono);
}
void text_draw(const Art *a, const char *s, float x, float y, float size, Color c, bool mono) {
    DrawTextEx(mono ? a->mono : a->display, s, (Vector2){x, y}, size, mono ? 0.6f : 1, c);
}

void neon_panel(Rectangle r, Color accent, float alpha) {
    DrawRectangleRec(r, Fade((Color){5, 14, 25, 255}, alpha));
    DrawRectangleLinesEx(r, 1, Fade(accent, 0.24f));
    DrawLineEx((Vector2){r.x, r.y}, (Vector2){r.x + 32, r.y}, 3, accent);
    DrawLineEx((Vector2){r.x, r.y}, (Vector2){r.x, r.y + 16}, 3, accent);
    DrawLineEx((Vector2){r.x + r.width - 32, r.y + r.height}, (Vector2){r.x + r.width, r.y + r.height}, 3,
               accent);
}
bool neon_button(const Art *a, Rectangle r, const char *label, Vector2 m, Color accent, bool primary) {
    bool hover = CheckCollisionPointRec(m, r);
    if (hover) {
        DrawRectangleRec((Rectangle){r.x - 3, r.y - 3, r.width + 6, r.height + 6}, Fade(accent, 0.12f));
        SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    }
    DrawRectangleRec(r, primary ? Fade(accent, hover ? 1 : .92f)
                                : Fade((Color){5, 18, 29, 255}, hover ? .98f : .88f));
    DrawRectangleLinesEx(r, hover ? 2 : 1, Fade(accent, hover ? 1 : .55f));
    float fontSize = 22;
    Vector2 sz = MeasureTextEx(a->display, label, fontSize, 1);
    while (sz.x > r.width - 22 && fontSize > 16) {
        fontSize -= 1;
        sz = MeasureTextEx(a->display, label, fontSize, 1);
    }
    text_draw(a, label, r.x + (r.width - sz.x) / 2, r.y + (r.height - fontSize) / 2, fontSize,
              primary ? (Color){7, 16, 23, 255} : accent, false);
    DrawTriangle((Vector2){r.x + r.width - 10, r.y}, (Vector2){r.x + r.width, r.y + 10},
                 (Vector2){r.x + r.width, r.y}, (Color){8, 16, 25, 255});
    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

void world_draw(const Art *a, float time, Vector2 mouse, float power, bool reduced, bool playing,
                int completedMask, int activeDistrict) {
    float t = reduced ? 0 : time;
    float px = reduced ? 0 : (mouse.x / VIEW_W - .5f) * 12, py = reduced ? 0 : (mouse.y / VIEW_H - .5f) * 7;
    ClearBackground((Color){5, 10, 23, 255});
    if (a->cityReady) {
        float district[3];
        for (int i = 0; i < 3; i++)
            district[i] = (completedMask & (1 << i)) ? 1 : .04f;
        if (playing) {
            if (activeDistrict >= 0 && activeDistrict < 3)
                district[activeDistrict] = fmaxf(district[activeDistrict], power);
            else
                for (int i = 0; i < 3; i++)
                    district[i] = fmaxf(district[i], power);
        }
        if (a->cityShaderReady) {
            float powers[] = {district[0], district[2], district[1]};
            SetShaderValue(a->cityShader, GetShaderLocation(a->cityShader, "districtPower"), powers,
                           SHADER_UNIFORM_VEC3);
            BeginShaderMode(a->cityShader);
        }
        DrawTexturePro(a->city, (Rectangle){0, 0, (float)a->city.width, (float)a->city.height},
                       (Rectangle){-18 + px, -12 + py, VIEW_W + 36, VIEW_H + 24}, (Vector2){0}, 0, WHITE);
        if (a->cityShaderReady)
            EndShaderMode();
    }
    DrawRectangleGradientV(0, 0, VIEW_W, VIEW_H, Fade((Color){3, 8, 18, 255}, .22f),
                           Fade((Color){2, 8, 17, 255}, .66f));
    if (playing)
        DrawRectangle(510, 85, 720, 730, Fade((Color){2, 8, 17, 255}, .30f));
    // Enseignes et ecrans : rythme lent, sans stroboscope.
    BeginBlendMode(BLEND_ADDITIVE);
    for (int i = 0; i < 10; i++) {
        float x = i < 5 ? 65 + i * 78 : 1280 + (i - 5) * 55;
        float y = 100 + (i * 73) % 260;
        float glow = .12f + .08f * sinf(t * (.6f + i * .08f) + i * 1.7f) + power * .12f;
        Color c = i % 3 == 0 ? NEON_PINK : i % 3 == 1 ? CYAN : NEON_YELLOW;
        DrawRectangleGradientH((int)x, (int)y, 24, 120, Fade(c, glow), Fade(c, 0));
        DrawLineEx((Vector2){x, y}, (Vector2){x, y + 100}, 2, Fade(c, glow * 2));
    }
    EndBlendMode();
    Rectangle screen = {1365 + px, 120 + py, 112, 118};
    DrawRectangleRec(screen, Fade((Color){5, 12, 27, 255}, .82f));
    DrawRectangleLinesEx(screen, 1, Fade(CYAN, .55f));
    const char *ads[] = {"NIGHT\nCITY", "STAY\nWIRED", "NEON\nNET"};
    int ad = reduced ? 0 : ((int)(t / 8) % 3);
    text_draw(a, ads[ad], screen.x + 9, screen.y + 18, 26, ad == 1 ? NEON_PINK : CYAN, false);
    DrawRectangle((int)screen.x, (int)(screen.y + fmodf(t * 18, screen.height)), (int)screen.width, 2,
                  Fade(CYAN, .20f));
    // Trafic autonome : silhouettes de vehicules et drones.
    if (!reduced)
        for (int i = 0; i < 5; i++) {
            float x = fmodf(t * (21 + i * 11) + i * 380, 1920) - 160;
            float y = 130 + i * 61 + sinf(t * .7f + i) * 5;
            Color c = i % 2 ? NEON_PINK : CYAN;
            DrawLineEx((Vector2){x - 38, y}, (Vector2){x, y}, 2, Fade(c, .24f));
            DrawRectangle((int)x, (int)y - 3, 22, 5, (Color){20, 28, 39, 255});
            DrawCircleV((Vector2){x + 22, y}, 2, c);
            DrawCircleV((Vector2){x, y}, 1, NEON_YELLOW);
        }
    if (!reduced)
        for (int i = 0; i < 170; i++) {
            float speed = 210 + (i % 7) * 41;
            float y = fmodf(t * speed + i * 83.17f, 1000) - 40;
            float x = fmodf(i * 131.7f - t * (40 + i % 5 * 5) + 3000, 1700) - 50;
            DrawLineEx((Vector2){x, y}, (Vector2){x - 5, y + 14 + (i % 4) * 4}, i % 4 == 0 ? 1.2f : .65f,
                       Fade(i % 7 == 0 ? NEON_PINK : CYAN, i % 3 == 0 ? .22f : .10f));
        }
    // Reflets sur le sol, repartis en dehors de la grille.
    for (int i = 0; i < 12; i++) {
        float x = (i * 139) % 1600, y = 810 + (i * 17) % 85;
        float w = 35 + 20 * sinf(t + i);
        DrawLineEx((Vector2){x, y}, (Vector2){x + w, y}, 2,
                   Fade(i % 2 ? CYAN : NEON_PINK, .12f + power * .1f));
    }
    for (int y = 0; y < VIEW_H; y += 4)
        DrawLine(0, y, VIEW_W, y, Fade(BLACK, .055f));
}

static void character_frame(const Art *a, int who, int frame, Rectangle d, float alpha) {
    if (alpha < .002f)
        return;
    Texture2D texture = a->characters[who];
    float w = texture.width / 4.0f, h = texture.height / 2.0f;
    float scale = d.height / fmaxf(1, a->characterHeight[who]);
    Vector2 feet = a->characterFeet[who][frame];
    Rectangle target = {d.x + d.width / 2 - feet.x * scale, d.y + d.height - feet.y * scale, w * scale,
                        h * scale};
    DrawTexturePro(texture, (Rectangle){(frame % 4) * w, (frame / 4) * h, w, h}, target, (Vector2){0}, 0,
                   Fade(WHITE, alpha));
}
static void character_blend(const Art *a, int who, Rectangle d, const float frames[4],
                            const float weights[4]) {
    if (!a->crewShaderReady) {
        for (int i = 0; i < 4; i++)
            character_frame(a, who, (int)frames[i], d, weights[i]);
        return;
    }
    Texture2D texture = a->characters[who];
    float w = texture.width / 4.0f, h = texture.height / 2.0f;
    float scale = d.height / fmaxf(1, a->characterHeight[who]);
    Vector2 anchor = a->characterFeet[who][0], offsets[4];
    for (int i = 0; i < 4; i++) {
        Vector2 feet = a->characterFeet[who][(int)frames[i]];
        offsets[i] = (Vector2){(feet.x - anchor.x) / w, (feet.y - anchor.y) / h};
    }
    Shader shader = a->crewShader;
    SetShaderValue(shader, GetShaderLocation(shader, "frames"), frames, SHADER_UNIFORM_VEC4);
    SetShaderValue(shader, GetShaderLocation(shader, "weights"), weights, SHADER_UNIFORM_VEC4);
    SetShaderValueV(shader, GetShaderLocation(shader, "offsets"), offsets, SHADER_UNIFORM_VEC2, 4);
    Rectangle target = {d.x + d.width / 2 - anchor.x * scale, d.y + d.height - anchor.y * scale, w * scale,
                        h * scale};
    BeginShaderMode(shader);
    DrawTexturePro(texture, (Rectangle){0, 0, (float)texture.width, (float)texture.height}, target,
                   (Vector2){0}, 0, WHITE);
    EndShaderMode();
}
void crew_draw(const Art *a, const Game *g, float time, Vector2 m, bool playing, bool reduced, bool tips) {
    static float previousTime = 0, talkWeight[3] = {0};
    float dt = fminf(fmaxf(time - previousTime, 0), .1f);
    previousTime = time;
    float t = reduced ? 0 : time;
    const char *names[] = {"LUCY", "DAVID", "REBECCA"};
    Rectangle dest[3];
    if (playing) {
        dest[0] = (Rectangle){203, 475, 244, 370};
        dest[1] = (Rectangle){1210, 407, 225, 425};
        dest[2] = (Rectangle){1400, 540, 177, 298};
    } else {
        dest[0] = (Rectangle){830, 304, 254, 550};
        dest[1] = (Rectangle){1035, 265, 270, 590};
        dest[2] = (Rectangle){1270, 410, 238, 440};
    }
    int speaking = reduced ? -1 : ((int)(t / 6) % 3);
    bool dialogue = !reduced && fmodf(t, 6) < 3.2f;
    if (playing && g && (g->demoBuilding || g->training))
        dest[0] = (Rectangle){83, 625, 145, 210};
    bool urgent = playing && g &&
                  (g->demoBuilding || g->training || g->phase == FLOWING || g->phase == EXPLOSION ||
                   g->phase == DEFEAT || g->phase == VICTORY);
    static uint32_t lastSeed = 0;
    static Phase lastPhase = DEFEAT;
    static int lastShocks = 0;
    static float eventUntil = 0;
    static int eventWho = 0;
    if (playing && g) {
        if (!g->training && !g->demo) {
            if (g->seed != lastSeed || (g->phase == COUNTDOWN && lastPhase != COUNTDOWN)) {
                eventWho = 0;
                eventUntil = time + 3.5f;
            }
            if (g->shocks > lastShocks || (g->phase == EXPLOSION && lastPhase != EXPLOSION)) {
                eventWho = 2;
                eventUntil = time + 4;
            }
            if (g->phase == VICTORY && lastPhase != VICTORY) {
                eventWho = 1;
                eventUntil = time + 5;
            }
            if (g->phase == DEFEAT && lastPhase != DEFEAT) {
                eventWho = 0;
                eventUntil = time + 5;
            }
        }
        lastSeed = g->seed;
        lastPhase = g->phase;
        lastShocks = g->shocks;
    }
    bool eventActive = playing && g && !g->training && !g->demo && time < eventUntil;
    int hovered = -1;
    for (int i = 0; i < 3; i++) {
        if (playing && g && (g->phase == VICTORY || g->phase == DEFEAT) && i == 0)
            continue;
        Rectangle d = dest[i];
        float breathing = reduced ? 0 : sinf(t * 1.8f + i * 2);
        d.y -= breathing * 1.2f;
        d.height += breathing * 1.2f;
        float naturalWidth = d.height * 250.0f / 512;
        d.x += (d.width - naturalWidth) / 2;
        d.width = naturalWidth;
        Rectangle hit = {d.x + d.width * .15f, d.y + d.height * .12f, d.width * .7f, d.height * .86f};
        bool hover = CheckCollisionPointRec(m, hit);
        if (hover) {
            hovered = i;
            SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
        }
        bool talking = (hover || (eventActive && eventWho == i) || (!urgent && speaking == i && dialogue));
        int frame = talking && !reduced && ((int)(t * 2.7f) % 3 != 0) ? 1 : 0;
        float targetTalk = talking && !reduced ? 1 : 0;
        talkWeight[i] += (targetTalk - talkWeight[i]) * (1 - expf(-dt * 7));
        DrawEllipse((int)(d.x + d.width * .5f), (int)(d.y + d.height - 5), d.width * .32f, 9,
                    Fade(BLACK, .42f));
        if (a->characterReady[i]) {
            float idle = (sinf(t * .9f + i) + 1) / 2;
            int idleFrame = fmodf(t + i * 1.3f, 4.7f) < .13f ? 2 : fmodf(t + i, 9) > 7 ? 3 : 0;
            float weight = reduced ? 0 : talkWeight[i];
            if (reduced)
                character_frame(a, i, 0, d, 1);
            else {
                float position = fmodf(t * 3.1f + i * .7f, 4), fraction = position - floorf(position);
                fraction = clamp01((fraction - .60f) / .40f);
                fraction = fraction * fraction * (3 - 2 * fraction);
                int first = 4 + (int)position, second = 4 + ((int)position + 1) % 4;
                if (idleFrame == 2)
                    idle = 0;
                float frames[4] = {(float)idleFrame, 1, (float)first, (float)second};
                float weights[4] = {(1 - weight) * (1 - idle * .14f), (1 - weight) * idle * .14f,
                                    weight * (1 - fraction), weight * fraction};
                character_blend(a, i, d, frames, weights);
            }
        } else if (a->crewReady) {
            float cw = a->crew.width / 3.0f, ch = a->crew.height / 2.0f;
            const float cropLeft[] = {200.0f / 512, 125.0f / 512, 80.0f / 512};
            DrawTexturePro(a->crew, (Rectangle){i * cw + cropLeft[i] * cw, frame * ch, cw * 250.0f / 512, ch},
                           d, (Vector2){0}, 0, WHITE);
        }
        if (hover)
            text_draw(a, names[i], d.x + 35, d.y + d.height - 8, 17, NEON_YELLOW, true);
    }
    if (hovered >= 0 && tips) {
        float x = hovered == 0 ? (playing ? 55 : 710) : 1170;
        float y = hovered == 0 ? (playing ? (g && g->training ? 670 : 445) : 230) : (playing ? 700 : 310);
        Rectangle bubble = {x, y, 365, 101};
        neon_panel(bubble, CYAN, .98f);
        text_draw(a, names[hovered], x + 14, y + 12, 17, NEON_YELLOW, true);
        text_draw(a, story_tip(g, hovered), x + 14, y + 40, 15, (Color){221, 238, 240, 255}, true);
    } else if (eventActive) {
        Rectangle bubble = {1190, 700, 355, 101};
        neon_panel(bubble, eventWho == 2 ? NEON_PINK : CYAN, .97f);
        text_draw(a, names[eventWho], 1204, 713, 16, NEON_YELLOW, true);
        text_draw(a, story_tip(g, eventWho), 1204, 743, 15, WHITE, true);
    } else if (dialogue && !urgent && !reduced) {
        const char *lines[] = {"Le reseau est encore tombe.", "On peut le remettre en route.",
                               "Alors, tu branches ou quoi ?"};
        float x = playing ? 1200 : 940, y = playing ? 335 : 202;
        Rectangle bubble = {x, y, 340, 65};
        neon_panel(bubble, speaking == 2 ? NEON_PINK : CYAN, .87f);
        text_draw(a, names[speaking], x + 12, y + 9, 14, NEON_YELLOW, true);
        text_draw(a, lines[speaking], x + 12, y + 33, 17, WHITE, true);
    }
}

static Vector2 port_pos(Rectangle r, Direction d) {
    static const float px[] = {.5f, 1, .5f, 0}, py[] = {0, .5f, 1, .5f};
    return (Vector2){r.x + r.width * px[d], r.y + r.height * py[d]};
}
static Vector2 curve(Rectangle r, Direction in, Direction out, float t) {
    Vector2 a = port_pos(r, in), b = port_pos(r, out), c = {r.x + r.width * .5f, r.y + r.height * .5f};
    // Une courbe quadratique joint exactement les deux ports du tuyau.
    Vector2 p = lerp2(a, c, t), q = lerp2(c, b, t);
    return lerp2(p, q, t);
}
static void path_draw(Rectangle r, Direction in, Direction out, float amount, float width, Color c) {
    int n = 28;
    float limit = clamp01(amount);
    for (int i = 0; i < n; i++) {
        float start = (float)i / n, end = (float)(i + 1) / n;
        if (start >= limit)
            break;
        if (end > limit)
            end = limit;
        Vector2 a = curve(r, in, out, start), b = curve(r, in, out, end);
        DrawLineEx(a, b, width, c);
        DrawCircleV(b, width * .5f, c);
    }
}
static void tile_art(const Art *a, int tile, Rectangle r, Color tint) {
    if (!a->tilesReady)
        return;
    float w = a->tiles.width / 3.0f, h = a->tiles.height / 2.0f;
    DrawTexturePro(a->tiles, (Rectangle){(tile % 3) * w, (tile / 3) * h, w, h}, r, (Vector2){0}, 0, tint);
}
static void textured_conduit(const Art *a, Rectangle r, Direction in, Direction out, bool wet) {
    Vector2 start = port_pos(r, in), end = port_pos(r, out), center = {r.x + r.width / 2, r.y + r.height / 2};
    float half = r.width * .22f;
    rlSetTexture(a->tiles.id);
    rlBegin(RL_QUADS);
    unsigned char brightness = wet ? 255 : 155;
    rlColor4ub(brightness, brightness, brightness, 255);
    for (int i = 0; i < 32; i++) {
        float t0 = i / 32.0f, t1 = (i + 1) / 32.0f;
        Vector2 p[2] = {curve(r, in, out, t0), curve(r, in, out, t1)}, n[2];
        float ts[2] = {t0, t1};
        for (int j = 0; j < 2; j++) {
            float t = ts[j];
            Vector2 tangent = {2 * ((1 - t) * (center.x - start.x) + t * (end.x - center.x)),
                               2 * ((1 - t) * (center.y - start.y) + t * (end.y - center.y))};
            float length = sqrtf(tangent.x * tangent.x + tangent.y * tangent.y);
            n[j] = (Vector2){-tangent.y / length * half, tangent.x / length * half};
        }
        float u0 = t0 / 3, u1 = t1 / 3, v0 = .175f, v1 = .325f;
        rlTexCoord2f(u0, v0);
        rlVertex2f(p[0].x - n[0].x, p[0].y - n[0].y);
        rlTexCoord2f(u0, v1);
        rlVertex2f(p[0].x + n[0].x, p[0].y + n[0].y);
        rlTexCoord2f(u1, v1);
        rlVertex2f(p[1].x + n[1].x, p[1].y + n[1].y);
        rlTexCoord2f(u1, v0);
        rlVertex2f(p[1].x - n[1].x, p[1].y - n[1].y);
    }
    rlEnd();
    rlSetTexture(0);
}
void pipe_draw(const Art *a, Rectangle r, Piece piece, bool wet, Direction in, Direction out, float progress,
               float t) {
    if (a->tilesReady) {
        BeginScissorMode((int)r.x, (int)r.y, (int)r.width, (int)r.height);
        tile_art(a, piece == SHOCK ? 3 : piece == BOMB && !wet ? 4 : 5, r, WHITE);
        if (piece >= SHOCK) {
            if (piece == BOMB && wet) {
                Vector2 center = {r.x + r.width / 2, r.y + r.height / 2};
                DrawCircleV(center, r.width * .24f, (Color){26, 29, 34, 255});
                DrawCircleLines((int)center.x, (int)center.y, r.width * .25f, NEON_YELLOW);
                DrawLineEx((Vector2){center.x - 12, center.y - 12}, (Vector2){center.x + 12, center.y + 12},
                           3, Fade(NEON_YELLOW, .6f));
                text_draw(a, "OFF", r.x + r.width * .35f, r.y + r.height * .78f, r.width * .14f, NEON_YELLOW,
                          true);
            }
            if (wet) {
                path_draw(r, in, out, progress, 14, Fade(CYAN, .35f));
                path_draw(r, in, out, progress, 6, CYAN);
            }
            EndScissorMode();
            return;
        }
        Direction d[2] = {WEST, EAST};
        int n = 0;
        for (int k = 0; k < 4; k++)
            if (game_ports(piece) & (1u << k))
                d[n++] = (Direction)k;
        path_draw(r, d[0], d[1], 1, r.width * .52f, (Color){3, 9, 15, 255});
        textured_conduit(a, r, d[0], d[1], wet);
        if (wet) {
            path_draw(r, in, out, progress, 15, Fade(CYAN, .30f));
            path_draw(r, in, out, progress, 8, (Color){23, 210, 226, 255});
            path_draw(r, in, out, progress, 3, (Color){204, 255, 252, 255});
        }
        for (int k = 0; k < 2; k++) {
            Vector2 p = port_pos(r, d[k]);
            Color color = wet ? CYAN : (Color){168, 186, 188, 255};
            if (d[k] == NORTH || d[k] == SOUTH)
                DrawLineEx((Vector2){p.x - 8, p.y}, (Vector2){p.x + 8, p.y}, 3, color);
            else
                DrawLineEx((Vector2){p.x, p.y - 8}, (Vector2){p.x, p.y + 8}, 3, color);
        }
        EndScissorMode();
        return;
    }
    if (piece >= SHOCK) {
        if (wet) {
            path_draw(r, in, out, progress, 23, Fade(CYAN, .18f));
            path_draw(r, in, out, progress, 7, CYAN);
        }
        Vector2 c = {r.x + r.width / 2, r.y + r.height / 2};
        if (piece == SHOCK) {
            Vector2 p[4] = {
                {c.x + 7, c.y - 21}, {c.x - 12, c.y + 2}, {c.x + 10, c.y - 2}, {c.x - 7, c.y + 21}};
            for (int i = 0; i < 3; i++)
                DrawLineEx(p[i], p[i + 1], 7, NEON_YELLOW);
            DrawCircleLines((int)c.x, (int)c.y, 27, Fade(NEON_YELLOW, .25f));
        } else {
            DrawCircleV(c, 17, (Color){69, 21, 42, 255});
            DrawCircleLines((int)c.x, (int)c.y, 17, NEON_PINK);
            DrawLineEx((Vector2){c.x + 9, c.y - 15}, (Vector2){c.x + 17, c.y - 23}, 3, NEON_PINK);
            DrawCircleV((Vector2){c.x + 18, c.y - 24}, 3, Fade(NEON_YELLOW, .6f + .4f * sinf(t * 4)));
            DrawLineEx((Vector2){c.x - 7, c.y - 7}, (Vector2){c.x + 7, c.y + 7}, 3, NEON_PINK);
            DrawLineEx((Vector2){c.x + 7, c.y - 7}, (Vector2){c.x - 7, c.y + 7}, 3, NEON_PINK);
        }
        return;
    }
    Direction d[2] = {WEST, EAST};
    int n = 0;
    for (int k = 0; k < 4; k++)
        if (game_ports(piece) & (1u << k))
            d[n++] = (Direction)k;
    path_draw(r, d[0], d[1], 1, 27, (Color){7, 12, 19, 255});
    path_draw(r, d[0], d[1], 1, 23, (Color){96, 115, 131, 255});
    path_draw(r, d[0], d[1], 1, 18, (Color){39, 55, 70, 255});
    path_draw(r, d[0], d[1], 1, 10, (Color){19, 32, 45, 255});
    if (wet) {
        path_draw(r, in, out, progress, 21, Fade(CYAN, .25f));
        path_draw(r, in, out, progress, 12, (Color){19, 166, 189, 255});
        path_draw(r, in, out, progress, 5, (Color){136, 255, 248, 255});
    }
    for (int k = 0; k < 2; k++) {
        Vector2 p = port_pos(r, d[k]);
        Vector2 q = lerp2(p, (Vector2){r.x + r.width / 2, r.y + r.height / 2}, .16f);
        if (d[k] == NORTH || d[k] == SOUTH) {
            DrawRectangle((int)q.x - 16, (int)q.y - 3, 32, 6, (Color){80, 97, 114, 255});
            DrawLine((int)q.x - 15, (int)q.y - 3, (int)q.x + 15, (int)q.y - 3, (Color){156, 178, 188, 255});
        } else {
            DrawRectangle((int)q.x - 3, (int)q.y - 16, 6, 32, (Color){80, 97, 114, 255});
            DrawLine((int)q.x - 3, (int)q.y - 15, (int)q.x - 3, (int)q.y + 15, (Color){156, 178, 188, 255});
        }
    }
}
Rectangle grid_bounds(const Game *g) {
    float side = g->size == 3 ? 360 : g->size == 4 ? 416 : 480;
    return (Rectangle){625 + (480 - side) / 2, 215 + (480 - side) / 2, side, side};
}
void grid_draw(const Art *a, const Game *g, Vector2 mouse, float time) {
    Rectangle b = grid_bounds(g);
    float tile = b.width / g->size;
    neon_panel((Rectangle){567, 143, 596, 647}, CYAN, .96f);
    text_draw(a, "NEON CIRCUIT", 625, 167, 27, CYAN, false);
    text_draw(a,
              g->demoBuilding ? "GUIDE ECHANGES"
              : g->demo       ? "SOLUTION"
                        : TextFormat("%s / %dx%d", game_difficulty(g->difficulty)->name, g->size, g->size),
              929, 177, 12, (Color){128, 156, 171, 255}, true);
    for (int x = 0; x < g->size; x++)
        text_draw(a, TextFormat("%d", x + 1), b.x + x * tile + tile / 2 - 5, b.y - 15, 11,
                  (Color){112, 149, 162, 255}, true);
    for (int y = 0; y < g->size; y++)
        text_draw(a, TextFormat("%d", y + 1), b.x - 12, b.y + y * tile + tile / 2 - 8, 11,
                  (Color){112, 149, 162, 255}, true);
    for (int y = 0; y < g->size; y++)
        for (int x = 0; x < g->size; x++) {
            const Cell *c = &g->cells[y][x];
            Rectangle r = {b.x + x * tile + 3, b.y + y * tile + 3, tile - 6, tile - 6};
            bool hover =
                CheckCollisionPointRec(mouse, r) && !c->wet && g->phase != VICTORY && g->phase != DEFEAT;
            Color edge = c->wet ? Fade(CYAN, .65f) : hover ? NEON_YELLOW : (Color){44, 65, 80, 255};
            DrawRectangleGradientV((int)r.x, (int)r.y, (int)r.width, (int)r.height, (Color){20, 34, 48, 255},
                                   (Color){10, 20, 32, 255});
            DrawRectangleLinesEx(r, hover ? 2 : 1, edge);
            if (hover)
                SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
            if (!c->revealed) {
                if (a->tilesReady)
                    tile_art(a, 2, r, hover ? WHITE : (Color){155, 176, 185, 255});
                else
                    text_draw(a, "?", r.x + 25, r.y + 12, 39,
                              hover ? NEON_YELLOW : (Color){81, 108, 130, 255}, false);
                DrawLine((int)r.x + 10, (int)r.y + 63, (int)r.x + 22, (int)r.y + 63, Fade(CYAN, .25f));
            } else {
                float amount = game_cell_fill(g, x, y);
                pipe_draw(a, r, c->piece, c->wet, c->in, c->out, amount, time);
            }
            if (g->feedbackTime > 0 && g->changedX == x && g->changedY == y) {
                DrawRectangleLinesEx((Rectangle){r.x - 1, r.y - 1, r.width + 2, r.height + 2}, 3,
                                     Fade(CYAN, g->feedbackTime / .65f));
            }
            if (g->training && g->focusX == x && g->focusY == y)
                DrawRectangleLinesEx((Rectangle){r.x - 2, r.y - 2, r.width + 4, r.height + 4}, 3,
                                     NEON_YELLOW);
            if (g->phase == EXPLOSION && g->x == x && g->y == y) {
                DrawRectangleLinesEx(r, 3, NEON_YELLOW);
                text_draw(a, TextFormat("%ds", (int)ceilf(g->bombTimer)), r.x + r.width * .30f,
                          r.y + r.height * .30f, r.width * .30f, NEON_YELLOW, true);
            }
            if (g->phase == DEFEAT && g->failureX == x && g->failureY == y) {
                DrawRectangleLinesEx(r, 3, NEON_PINK);
                DrawLineEx((Vector2){r.x + 8, r.y + 8}, (Vector2){r.x + r.width - 8, r.y + r.height - 8}, 3,
                           NEON_PINK);
                DrawLineEx((Vector2){r.x + r.width - 8, r.y + 8}, (Vector2){r.x + 8, r.y + r.height - 8}, 3,
                           NEON_PINK);
            }
            if (g->demoBuilding && g->demoIndex < g->demoCount) {
                DemoAction next = g->demoActions[g->demoIndex];
                if (next.x == x && next.y == y) {
                    DrawRectangleLinesEx((Rectangle){r.x - 2, r.y - 2, r.width + 4, r.height + 4}, 3,
                                         NEON_YELLOW);
                }
            }
            DrawCircle((int)r.x + 5, (int)r.y + 5, 1, edge);
            DrawCircle((int)(r.x + r.width - 5), (int)(r.y + r.height - 5), 1, edge);
        }
    float entry = b.y + g->entryRow * tile + tile / 2, exit = b.y + g->exitRow * tile + tile / 2;
    DrawLineEx((Vector2){b.x - 40, entry}, (Vector2){b.x - 1, entry}, 14, CYAN);
    DrawTriangle((Vector2){b.x - 17, entry - 7}, (Vector2){b.x - 17, entry + 7}, (Vector2){b.x - 7, entry},
                 WHITE);
    DrawLineEx((Vector2){b.x + b.width + 1, exit}, (Vector2){b.x + b.width + 40, exit}, 14,
               g->phase == VICTORY ? NEON_YELLOW : Fade(CYAN, .5f));
    DrawCircleLines((int)(b.x + b.width + 38), (int)exit, 17, g->phase == VICTORY ? NEON_YELLOW : CYAN);
    text_draw(a, "IN", b.x - 43, entry - 31, 12, CYAN, true);
    text_draw(a, "OUT", b.x + b.width + 14, exit - 32, 12, CYAN, true);
}
