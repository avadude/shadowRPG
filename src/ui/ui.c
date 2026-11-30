/* Owner: Anurag.
 * Title / pause / game-over / victory screens and the HUD. Everything is drawn in the
 * 320x180 virtual resolution, so the pixel font scales up cleanly with the game. */

#include "ui.h"

#include <math.h>

#include "art.h"

static const Color CYAN_C = {90, 225, 255, 255};
static const Color GREY_C = {150, 160, 180, 255};
static const Color GOLD_C = {245, 200, 70, 255};

void ui_text(const char *text, int x, int y, int size, Color c)
{
    DrawText(text, x + 1, y + 1, size, (Color){0, 0, 0, c.a});
    DrawText(text, x, y, size, c);
}

void ui_text_center(const char *text, int y, int size, Color c)
{
    int w = MeasureText(text, size);
    ui_text(text, (VIEW_W - w) / 2, y, size, c);
}

static void glow(int x, int y, float radius, Color c)
{
    DrawCircleGradient(x, y, radius, c, (Color){0, 0, 0, 0});
}

void ui_draw_title(float t)
{
    DrawRectangleGradientV(0, 0, VIEW_W, VIEW_H, (Color){8, 10, 20, 255}, (Color){22, 28, 52, 255});

    for (int x = 0; x < VIEW_W / TILE_SIZE; x++) {
        for (int y = 0; y < 6; y++) {
            art_draw(y == 5 ? SPR_WALL_FACE : SPR_WALL_TOP, (float)(x * TILE_SIZE), (float)(y * TILE_SIZE), false, WHITE);
        }
        for (int y = 6; y < 12; y++) {
            art_draw(((x + y) % 5 == 0) ? SPR_FLOOR2 : SPR_FLOOR0, (float)(x * TILE_SIZE), (float)(y * TILE_SIZE), false, WHITE);
        }
    }

    /* two torches on the wall */
    int frame = ((int)(t * 8.0f)) & 1;
    art_draw(frame ? SPR_TORCH_A : SPR_TORCH_B, 40.0f, 80.0f, false, WHITE);
    art_draw(frame ? SPR_TORCH_B : SPR_TORCH_A, 264.0f, 80.0f, false, WHITE);

    /* hero and skeleton face each other */
    float bob = sinf(t * 3.0f) * 1.0f;
    art_draw(SPR_PLAYER_A, 112.0f, 100.0f + bob, false, WHITE);
    art_draw(SPR_SKEL_A, 192.0f, 100.0f - bob, true, WHITE);

    /* darkness + cyan glow */
    DrawRectangleGradientV(0, 100, VIEW_W, 80, (Color){0, 0, 0, 0}, (Color){0, 0, 0, 220});
    BeginBlendMode(BLEND_ADDITIVE);
    float flick = 4.0f * sinf(t * 9.0f);
    glow(48, 88, 70.0f + flick, (Color){30, 110, 140, 255});
    glow(272, 88, 70.0f - flick, (Color){30, 110, 140, 255});
    EndBlendMode();

    DrawRectangle(0, 0, VIEW_W, 76, (Color){0, 0, 0, 120});
    ui_text_center("SHADOW RPG", 14, 30, CYAN_C);
    ui_text_center("a dungeon crawler in C and Raylib", 50, 10, GREY_C);

    if (((int)(t * 2.0f)) % 2 == 0) {
        ui_text_center("PRESS ENTER TO START", 128, 10, WHITE);
    }
    ui_text_center("WASD move   SPACE attack   P pause   R new dungeon", 148, 10, GREY_C);
    ui_text_center("Avadhut  Raunak  Anurag", 164, 10, GOLD_C);
}

static void draw_minimap(const World *w, float t)
{
    const Level *lv = &w->level;
    int ox = VIEW_W - MAP_W - 6;
    int oy = 6;
    DrawRectangle(ox - 2, oy - 2, MAP_W + 4, MAP_H + 4, (Color){0, 0, 0, 150});
    for (int y = 0; y < MAP_H; y++) {
        for (int x = 0; x < MAP_W; x++) {
            if (lv->tiles[y][x] != TILE_WALL) {
                DrawRectangle(ox + x, oy + y, 1, 1, (Color){64, 80, 120, 255});
            }
        }
    }
    if (!lv->key_taken) {
        DrawRectangle(ox + (int)(lv->key_pos.x / TILE_SIZE) - 1, oy + (int)(lv->key_pos.y / TILE_SIZE) - 1, 3, 3, GOLD_C);
    }
    if (((int)(t * 3.0f)) & 1) {
        DrawRectangle(ox + (int)(lv->exit_pos.x / TILE_SIZE) - 1, oy + (int)(lv->exit_pos.y / TILE_SIZE) - 1, 3, 3,
                      (Color){70, 230, 130, 255});
    }
    for (int i = 0; i < w->enemy_count; i++) {
        if (w->enemies[i].alive) {
            DrawRectangle(ox + (int)(w->enemies[i].pos.x / TILE_SIZE), oy + (int)(w->enemies[i].pos.y / TILE_SIZE), 2, 2,
                          (Color){230, 70, 70, 255});
        }
    }
    DrawRectangle(ox + (int)(w->player.pos.x / TILE_SIZE) - 1, oy + (int)(w->player.pos.y / TILE_SIZE) - 1, 3, 3, CYAN_C);
}

void ui_draw_hud(const World *w, float t, bool show_minimap)
{
    const Player *p = &w->player;

    for (int i = 0; i < p->max_hp; i++) {
        art_draw_region(i < p->hp ? SPR_HEART : SPR_HEART_EMPTY, 9, 8, (float)(6 + i * 11), 6.0f, false, WHITE);
    }
    if (p->hp <= 1 && !w->player_dead) { /* low health warning pulse */
        unsigned char a = (unsigned char)(40.0f + 30.0f * sinf(t * 8.0f));
        DrawRectangleLines(0, 0, VIEW_W, VIEW_H, (Color){255, 40, 50, a});
        DrawRectangleLines(1, 1, VIEW_W - 2, VIEW_H - 2, (Color){255, 40, 50, a});
    }

    art_draw(SPR_KEY, 4.0f, 14.0f, false, p->has_key ? WHITE : (Color){70, 70, 90, 170});
    ui_text(p->has_key ? "KEY FOUND" : "FIND THE KEY", 22, 20, 10, p->has_key ? GOLD_C : GREY_C);
    ui_text(TextFormat("SLAIN %d", p->kills), 6, 34, 10, GREY_C);

    if (show_minimap) {
        draw_minimap(w, t);
    }

    if (w->hint_timer > 0.0f) {
        unsigned char a = (unsigned char)(w->hint_timer > 0.5f ? 255 : (int)(w->hint_timer * 510.0f));
        ui_text_center("THE EXIT IS LOCKED - FIND THE KEY", 150, 10, (Color){255, 120, 110, a});
    } else if (p->has_key) {
        ui_text_center("REACH THE GLOWING STAIRS", 166, 10, (Color){110, 240, 170, 200});
    }
}

void ui_draw_pause(void)
{
    DrawRectangle(0, 0, VIEW_W, VIEW_H, (Color){0, 0, 0, 150});
    ui_text_center("PAUSED", 56, 30, CYAN_C);
    ui_text_center("P resume     Q title screen", 100, 10, WHITE);
}

void ui_draw_gameover(const World *w, float t)
{
    DrawRectangle(0, 0, VIEW_W, VIEW_H, (Color){70, 0, 8, 165});
    ui_text_center("YOU DIED", 40, 30, (Color){255, 80, 80, 255});
    ui_text_center(TextFormat("Enemies slain: %d", w->player.kills), 88, 10, WHITE);
    ui_text_center(TextFormat("Dungeon seed: %u", (unsigned)w->level.seed), 102, 10, GREY_C);
    if (((int)(t * 2.0f)) % 2 == 0) {
        ui_text_center("ENTER try again    ESC title", 136, 10, WHITE);
    }
}

void ui_draw_victory(const World *w, float t)
{
    DrawRectangle(0, 0, VIEW_W, VIEW_H, (Color){0, 40, 50, 175});
    ui_text_center("ESCAPED!", 40, 30, (Color){110, 240, 170, 255});
    ui_text_center(TextFormat("Enemies slain: %d", w->player.kills), 88, 10, WHITE);
    ui_text_center(TextFormat("Time: %d s", (int)w->time), 102, 10, WHITE);
    ui_text_center(TextFormat("Dungeon seed: %u", (unsigned)w->level.seed), 116, 10, GREY_C);
    if (((int)(t * 2.0f)) % 2 == 0) {
        ui_text_center("ENTER play again    ESC title", 142, 10, WHITE);
    }
}
