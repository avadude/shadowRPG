/* Title / pause / game-over / victory screens and HUD (320x180 virtual target). */

#include "ui.h"

#include <math.h>

#include "art.h"

static const Color CYAN_C = {90, 225, 255, 255};
static const Color GREY_C = {160, 170, 190, 255};
static const Color GOLD_C = {245, 200, 70, 255};
static const Color CRIMSON_C = {235, 80, 95, 255};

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
            Sprite ws = (y == 5) ? SPR_WALL_MID : ((y == 4) ? SPR_WALL_TOP_MID : SPR_FLOOR_0);
            if (y < 4) {
                DrawRectangle(x * TILE_SIZE, y * TILE_SIZE, TILE_SIZE, TILE_SIZE, (Color){18, 15, 24, 255});
            } else {
                art_draw(ws, (float)(x * TILE_SIZE), (float)(y * TILE_SIZE), false, WHITE);
            }
        }
        for (int y = 6; y < 12; y++) {
            Sprite fs = ((x + y) % 5 == 0) ? SPR_FLOOR_4 : (Sprite)(SPR_FLOOR_0 + ((x + y) & 3));
            art_draw(fs, (float)(x * TILE_SIZE), (float)(y * TILE_SIZE), false, WHITE);
        }
    }

    /* Animated fountains + torches + chest */
    int ff = ((int)(t * 6.0f)) % 3;
    art_draw((Sprite)(SPR_FOUNTAIN_BLUE_0 + ff), 64.0f, 64.0f, false, WHITE);
    art_draw((Sprite)(SPR_FOUNTAIN_BASIN_BLUE_0 + ff), 64.0f, 80.0f, false, WHITE);
    art_draw((Sprite)(SPR_FOUNTAIN_RED_0 + ff), 240.0f, 64.0f, false, WHITE);
    art_draw((Sprite)(SPR_FOUNTAIN_BASIN_RED_0 + ff), 240.0f, 80.0f, false, WHITE);

    int tf = ((int)(t * 8.0f)) & 1;
    art_draw(tf ? SPR_TORCH_A : SPR_TORCH_B, 32.0f, 80.0f, false, WHITE);
    art_draw(tf ? SPR_TORCH_B : SPR_TORCH_A, 272.0f, 80.0f, false, WHITE);
    art_draw(SPR_CHEST_CLOSED, 152.0f, 96.0f, false, WHITE);

    /* Hero knight_m vs Big Demon boss */
    int anim4 = ((int)(t * 6.0f)) & 3;
    art_draw_anchored((Sprite)(SPR_HERO_IDLE_0 + anim4), 108.0f, 128.0f, false, WHITE);
    art_draw_anchored((Sprite)(SPR_BOSS_IDLE_0 + anim4), 212.0f, 130.0f, true, WHITE);

    DrawRectangleGradientV(0, 102, VIEW_W, 78, (Color){0, 0, 0, 0}, (Color){0, 0, 0, 230});
    BeginBlendMode(BLEND_ADDITIVE);
    float flick = 4.0f * sinf(t * 9.0f);
    glow(40, 88, 70.0f + flick, (Color){30, 110, 140, 255});
    glow(280, 88, 70.0f - flick, (Color){140, 45, 45, 255});
    EndBlendMode();

    DrawRectangle(0, 0, VIEW_W, 72, (Color){0, 0, 0, 135});
    if (!art_has_title_logo()) {
        ui_text_center("SHADOW ABYSS", 12, 30, CYAN_C);
        ui_text_center("Descend into the Demon Crypt", 46, 10, GREY_C);
    }

    if (((int)(t * 2.0f)) % 2 == 0) {
        ui_text_center("PRESS ENTER TO START", 134, 10, WHITE);
    }
    ui_text_center("WASD move   LMB/SPACE sword   RMB/K bow   P pause", 150, 10, GREY_C);
}

void ui_draw_title_hd(float t)
{
    int sw = GetScreenWidth();
    int sh = GetScreenHeight();
    int scale = sw / VIEW_W;
    if (sh / VIEW_H < scale) {
        scale = sh / VIEW_H;
    }
    if (scale < 1) {
        scale = 1;
    }
    float ox = (float)((sw - VIEW_W * scale) / 2);
    float oy = (float)((sh - VIEW_H * scale) / 2);

    if (art_has_title_logo()) {
        float logo_w = 216.0f * (float)scale;
        float logo_h = logo_w * (400.0f / 1200.0f);
        float bob = sinf(t * 2.0f) * 1.5f * (float)scale;
        art_draw_title_logo(ox + ((float)(VIEW_W * scale) - logo_w) * 0.5f, oy + 4.0f * (float)scale + bob, logo_w, logo_h);
    }

    const char *credit = "made by avadhut raunak anurag";
    int font_sz = (scale >= 3) ? (4 * scale) : 12;
    int tw = MeasureText(credit, font_sz);
    int tx = (int)(ox + ((float)(VIEW_W * scale) - (float)tw) * 0.5f);
    int ty = (int)(oy + 167.0f * (float)scale);
    DrawText(credit, tx + 1, ty + 1, font_sz, (Color){0, 0, 0, 220});
    DrawText(credit, tx, ty, font_sz, (Color){200, 175, 110, 220});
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
                DrawRectangle(ox + x, oy + y, 1, 1,
                              (lv->floor == 2) ? (Color){110, 58, 75, 255} : (Color){64, 80, 120, 255});
            }
        }
    }
    for (int i = 0; i < lv->chest_count; i++) {
        if (!lv->chests[i].opened) {
            DrawRectangle(ox + (int)(lv->chests[i].pos.x / TILE_SIZE) - 1,
                          oy + (int)(lv->chests[i].pos.y / TILE_SIZE) - 1, 2, 2, (Color){255, 180, 50, 255});
        }
    }
    if (lv->key_spawned && !lv->key_taken) {
        DrawRectangle(ox + (int)(lv->key_pos.x / TILE_SIZE) - 1, oy + (int)(lv->key_pos.y / TILE_SIZE) - 1, 3, 3, GOLD_C);
    }
    if (((int)(t * 3.0f)) & 1) {
        DrawRectangle(ox + (int)(lv->exit_pos.x / TILE_SIZE) - 1, oy + (int)(lv->exit_pos.y / TILE_SIZE) - 1, 3, 3,
                      (Color){70, 230, 130, 255});
    }
    for (int i = 0; i < w->enemy_count; i++) {
        if (w->enemies[i].alive) {
            int sz = w->enemies[i].is_boss ? 3 : 2;
            DrawRectangle(ox + (int)(w->enemies[i].pos.x / TILE_SIZE), oy + (int)(w->enemies[i].pos.y / TILE_SIZE), sz, sz,
                          w->enemies[i].is_boss ? (Color){255, 60, 160, 255} : (Color){230, 70, 70, 255});
        }
    }
    DrawRectangle(ox + (int)(w->player.pos.x / TILE_SIZE) - 1, oy + (int)(w->player.pos.y / TILE_SIZE) - 1, 3, 3, CYAN_C);
}

static const Enemy *find_living_boss(const World *w)
{
    for (int i = 0; i < w->enemy_count; i++) {
        if (w->enemies[i].alive && w->enemies[i].is_boss) {
            return &w->enemies[i];
        }
    }
    return NULL;
}

void ui_draw_hud(const World *w, float t, bool show_minimap)
{
    const Player *p = &w->player;
    const Level *lv = &w->level;

    for (int i = 0; i < p->max_hp; i++) {
        art_draw(i < p->hp ? SPR_HEART_FULL : SPR_HEART_EMPTY, (float)(6 + i * 14), 5.0f, false, WHITE);
    }
    if (p->hp <= 1 && !w->player_dead) {
        unsigned char a = (unsigned char)(45.0f + 35.0f * sinf(t * 8.0f));
        DrawRectangleLines(0, 0, VIEW_W, VIEW_H, (Color){255, 40, 50, a});
        DrawRectangleLines(1, 1, VIEW_W - 2, VIEW_H - 2, (Color){255, 40, 50, a});
    }

    if (lv->floor == 1) {
        art_draw(SPR_KEY_BOSS, 4.0f, 18.0f, false, p->has_boss_key ? WHITE : (Color){80, 80, 100, 170});
        ui_text(p->has_boss_key ? "BOSS KEY FOUND" : "FIND BOSS KEY", 22, 22, 10, p->has_boss_key ? CRIMSON_C : GREY_C);
    } else {
        art_draw(SPR_KEY_MAIN, 4.0f, 18.0f, false, p->has_key ? WHITE : (Color){80, 80, 100, 170});
        ui_text(p->has_key ? "EXIT KEY FOUND" : "DEFEAT MALAKOR", 22, 22, 10, p->has_key ? GOLD_C : CRIMSON_C);
    }

    ui_text(TextFormat("FL %d   SLAIN %d", lv->floor, p->kills), 6, 35, 10, GREY_C);
    if (p->has_bow) {
        ui_text("BOW [K/RMB]", 6, 46, 10, CYAN_C);
    }

    if (show_minimap) {
        draw_minimap(w, t);
    }

    const Enemy *boss = find_living_boss(w);
    if (boss != NULL) {
        int bw = 160;
        int bx = (VIEW_W - bw) / 2;
        int by = VIEW_H - 16;
        ui_text_center("MALAKOR, ABYSSAL FIEND", by - 11, 10, CRIMSON_C);
        DrawRectangle(bx - 1, by - 1, bw + 2, 8, (Color){15, 8, 12, 220});
        DrawRectangleLines(bx - 1, by - 1, bw + 2, 8, (Color){220, 180, 160, 220});
        int fill = bw * boss->hp / boss->max_hp;
        DrawRectangle(bx, by, fill, 6, (boss->hp <= boss->max_hp / 2) ? (Color){255, 65, 40, 255} : (Color){205, 45, 70, 255});
    }

    if (w->toast_timer > 0.0f) {
        unsigned char a = (unsigned char)(w->toast_timer > 0.5f ? 255 : (int)(w->toast_timer * 510.0f));
        int ty = (boss != NULL) ? 140 : 154;
        ui_text_center(w->toast, ty, 10, (Color){255, 230, 120, a});
    } else if (w->hint_timer > 0.0f) {
        unsigned char a = (unsigned char)(w->hint_timer > 0.5f ? 255 : (int)(w->hint_timer * 510.0f));
        const char *msg = (lv->floor == 1) ? "LOCKED - FIND THE BOSS KEY IN A CHEST" : "LOCKED - DEFEAT MALAKOR FOR THE KEY";
        ui_text_center(msg, 146, 10, (Color){255, 120, 110, a});
    } else if (lv->floor == 1 && p->has_boss_key) {
        ui_text_center("REACH THE STAIRS TO FACE THE BOSS", 166, 10, (Color){110, 240, 170, 220});
    } else if (lv->floor == 2 && p->has_key) {
        ui_text_center("ESCAPE THROUGH THE NORTH DOOR!", 166, 10, (Color){110, 240, 170, 220});
    }
}

void ui_draw_pause(void)
{
    DrawRectangle(0, 0, VIEW_W, VIEW_H, (Color){0, 0, 0, 155});
    ui_text_center("PAUSED", 56, 30, CYAN_C);
    ui_text_center("P resume     Q title screen", 100, 10, WHITE);
}

void ui_draw_gameover(const World *w, float t)
{
    DrawRectangle(0, 0, VIEW_W, VIEW_H, (Color){70, 0, 8, 175});
    ui_text_center("YOU DIED", 40, 30, (Color){255, 80, 80, 255});
    ui_text_center(TextFormat("Reached Floor %d   Enemies slain: %d", w->level.floor, w->player.kills), 86, 10, WHITE);
    ui_text_center(TextFormat("Dungeon seed: %u", (unsigned)w->level.seed), 102, 10, GREY_C);
    if (((int)(t * 2.0f)) % 2 == 0) {
        ui_text_center("ENTER try again    ESC title", 136, 10, WHITE);
    }
}

void ui_draw_victory(const World *w, float t)
{
    DrawRectangle(0, 0, VIEW_W, VIEW_H, (Color){0, 40, 50, 175});
    ui_text_center("ESCAPED!", 38, 30, (Color){110, 240, 170, 255});
    ui_text_center("You conquered the Shadow Abyss!", 72, 10, GOLD_C);
    ui_text_center(TextFormat("Enemies slain: %d   Time: %d s", w->player.kills, (int)w->time), 92, 10, WHITE);
    ui_text_center(TextFormat("Dungeon seed: %u", (unsigned)w->level.seed), 108, 10, GREY_C);
    if (((int)(t * 2.0f)) % 2 == 0) {
        ui_text_center("ENTER play again    ESC title", 142, 10, WHITE);
    }
}
