/* Owner: Avadhut.
 * Renders the game into a 320x180 virtual target (point-filtered, scaled by whole numbers),
 * with a smooth camera, y-sorted entities, particles, and a 2D lightmap (additive cyan glow,
 * multiplied over the scene). */

#include "engine.h"

#include <math.h>

#include "art.h"

#define PI_F 3.14159265f

static RenderTexture2D scene;
static RenderTexture2D lightmap;
static Vec2 cam;
static bool cam_ready = false;
static int off_x = 0; /* camera offset in whole pixels, screen shake included */
static int off_y = 0;
static float shake = 0.0f;

void engine_init(void)
{
    scene = LoadRenderTexture(VIEW_W, VIEW_H);
    lightmap = LoadRenderTexture(VIEW_W, VIEW_H);
    SetTextureFilter(scene.texture, TEXTURE_FILTER_POINT);
    SetTextureFilter(lightmap.texture, TEXTURE_FILTER_BILINEAR);
}

void engine_shutdown(void)
{
    UnloadRenderTexture(scene);
    UnloadRenderTexture(lightmap);
}

void engine_shake(float amount)
{
    if (amount > shake) {
        shake = amount;
    }
}

static float clampf(float v, float lo, float hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

void engine_update_camera(const World *w, bool snap, float dt)
{
    float tx = clampf(w->player.pos.x - VIEW_W / 2.0f, 0.0f, (float)(MAP_W * TILE_SIZE - VIEW_W));
    float ty = clampf(w->player.pos.y - VIEW_H / 2.0f, 0.0f, (float)(MAP_H * TILE_SIZE - VIEW_H));
    if (snap || !cam_ready) {
        cam = (Vec2){tx, ty};
        cam_ready = true;
    } else {
        cam.x += (tx - cam.x) * 0.15f;
        cam.y += (ty - cam.y) * 0.15f;
    }
    off_x = (int)(cam.x + 0.5f);
    off_y = (int)(cam.y + 0.5f);

    int s = (int)shake;
    if (s > 0) {
        off_x += GetRandomValue(-s, s);
        off_y += GetRandomValue(-s, s);
    }
    shake -= 18.0f * dt;
    if (shake < 0.0f) {
        shake = 0.0f;
    }
}

/* ---------------------------------------------------------------- lighting */

static void add_light(Vec2 world_pos, float radius, Color inner)
{
    DrawCircleGradient((int)(world_pos.x - (float)off_x), (int)(world_pos.y - (float)off_y), radius, inner,
                       (Color){0, 0, 0, 0});
}

void engine_build_lightmap(const World *w, float t)
{
    BeginTextureMode(lightmap);
    ClearBackground((Color){34, 38, 66, 255}); /* ambient darkness: raise to brighten the whole level */
    BeginBlendMode(BLEND_ADDITIVE);

    /* player lantern */
    add_light(w->player.pos, 92.0f + 2.0f * sinf(t * 6.0f), (Color){235, 225, 205, 255});

    /* cyan torches with flicker */
    for (int i = 0; i < w->level.torch_count; i++) {
        Vec2 p = w->level.torches[i];
        p.y += 10.0f;
        float flick = 6.0f * sinf(t * 9.0f + (float)i * 1.7f) + 3.0f * sinf(t * 23.0f + (float)i);
        add_light(p, 70.0f + flick, (Color){55, 190, 235, 255});
    }

    if (!w->level.key_taken) {
        add_light(w->level.key_pos, 26.0f + 3.0f * sinf(t * 5.0f), (Color){200, 160, 40, 255});
    }
    Color exit_col = w->player.has_key ? (Color){40, 220, 140, 255} : (Color){150, 40, 40, 255};
    add_light(w->level.exit_pos, 34.0f + 4.0f * sinf(t * 4.0f), exit_col);

    EndBlendMode();
    EndTextureMode();
}

/* ---------------------------------------------------------------- scene */

void engine_begin_scene(void)
{
    BeginTextureMode(scene);
    ClearBackground(BLACK);
}

void engine_end_scene(void)
{
    EndTextureMode();
}

void engine_draw_lightmap(void)
{
    BeginBlendMode(BLEND_MULTIPLIED);
    DrawTextureRec(lightmap.texture, (Rectangle){0.0f, 0.0f, (float)VIEW_W, -(float)VIEW_H}, (Vector2){0.0f, 0.0f}, WHITE);
    EndBlendMode();
}

typedef struct {
    float y; /* bottom edge, the sort key */
    int is_enemy;
    int index;
} Drawable;

static void draw_shadow(Vec2 p)
{
    DrawEllipse((int)(p.x - (float)off_x), (int)(p.y - (float)off_y) + 4, 6.0f, 3.0f, (Color){0, 0, 0, 90});
}

static void draw_slash(const Player *p)
{
    float prog = 1.0f - p->attack_timer / ATTACK_TIME;
    float ang = atan2f(p->face.y, p->face.x) * 180.0f / PI_F;
    Vector2 c = {p->pos.x - (float)off_x + p->face.x * 5.0f, p->pos.y - (float)off_y + p->face.y * 5.0f};
    unsigned char a = (unsigned char)(255.0f * (1.0f - prog * 0.7f));
    DrawRing(c, 10.0f, 19.0f, ang - 65.0f, ang - 65.0f + 130.0f * prog, 16, (Color){120, 220, 255, (unsigned char)(a / 2)});
    DrawRing(c, 15.0f, 19.0f, ang - 65.0f, ang - 65.0f + 130.0f * prog, 16, (Color){235, 250, 255, a});
}

void engine_draw_world(const World *w, float t)
{
    const Level *lv = &w->level;

    /* layer 1: floor, walls, stairs */
    int tx0 = off_x / TILE_SIZE;
    int ty0 = off_y / TILE_SIZE;
    int tx1 = (off_x + VIEW_W) / TILE_SIZE + 1;
    int ty1 = (off_y + VIEW_H) / TILE_SIZE + 1;
    if (tx0 < 0) tx0 = 0;
    if (ty0 < 0) ty0 = 0;
    if (tx1 > MAP_W - 1) tx1 = MAP_W - 1;
    if (ty1 > MAP_H - 1) ty1 = MAP_H - 1;

    for (int ty = ty0; ty <= ty1; ty++) {
        for (int tx = tx0; tx <= tx1; tx++) {
            float sx = (float)(tx * TILE_SIZE - off_x);
            float sy = (float)(ty * TILE_SIZE - off_y);
            uint8_t tile = lv->tiles[ty][tx];
            if (tile == TILE_WALL) {
                bool face = ty + 1 < MAP_H && lv->tiles[ty + 1][tx] != TILE_WALL;
                art_draw(face ? SPR_WALL_FACE : SPR_WALL_TOP, sx, sy, false, WHITE);
            } else {
                int v = (tx * 31 + ty * 17) % 11;
                art_draw(v == 0 ? SPR_FLOOR1 : (v == 5 ? SPR_FLOOR2 : SPR_FLOOR0), sx, sy, false, WHITE);
                if (tile == TILE_EXIT) {
                    art_draw(w->player.has_key ? SPR_EXIT_OPEN : SPR_EXIT_LOCKED, sx, sy, false, WHITE);
                }
            }
        }
    }

    /* layer 2: wall torches and the key */
    for (int i = 0; i < lv->torch_count; i++) {
        int frame = ((int)(t * 8.0f) + i) & 1;
        art_draw(frame ? SPR_TORCH_A : SPR_TORCH_B, lv->torches[i].x - 8.0f - (float)off_x,
                 lv->torches[i].y - 8.0f - (float)off_y, false, WHITE);
    }
    if (!lv->key_taken) {
        float bob = sinf(t * 4.0f) * 2.0f;
        art_draw(SPR_KEY, lv->key_pos.x - 8.0f - (float)off_x, lv->key_pos.y - 8.0f - (float)off_y + bob, false, WHITE);
    }

    /* layer 3: player and enemies, sorted by their bottom Y */
    Drawable list[MAX_ENEMIES + 1];
    int n = 0;
    list[n++] = (Drawable){w->player.pos.y, 0, 0};
    for (int i = 0; i < w->enemy_count; i++) {
        if (w->enemies[i].alive) {
            list[n++] = (Drawable){w->enemies[i].pos.y, 1, i};
        }
    }
    for (int i = 1; i < n; i++) { /* insertion sort, n <= 13 */
        Drawable d = list[i];
        int j = i - 1;
        while (j >= 0 && list[j].y > d.y) {
            list[j + 1] = list[j];
            j--;
        }
        list[j + 1] = d;
    }

    for (int i = 0; i < n; i++) {
        if (!list[i].is_enemy) {
            const Player *p = &w->player;
            draw_shadow(p->pos);
            bool blink = p->iframes > 0.0f && (((int)(p->iframes * 20.0f)) & 1);
            if (!blink) {
                bool alt = p->moving && (((int)(t * 9.0f)) & 1);
                art_draw(alt ? SPR_PLAYER_B : SPR_PLAYER_A, p->pos.x - 8.0f - (float)off_x,
                         p->pos.y - 11.0f - (float)off_y, p->face.x < -0.1f, WHITE);
            }
        } else {
            const Enemy *e = &w->enemies[list[i].index];
            draw_shadow(e->pos);
            bool alt = e->state == ENEMY_CHASE && (((int)(t * 7.0f)) & 1);
            Color tint = e->hurt > 0.0f ? (Color){255, 110, 110, 255} : WHITE;
            float sx = e->pos.x - 8.0f - (float)off_x;
            float sy = e->pos.y - 11.0f - (float)off_y;
            art_draw(alt ? SPR_SKEL_B : SPR_SKEL_A, sx, sy, w->player.pos.x < e->pos.x, tint);
            if (e->hp < ENEMY_MAX_HP) {
                DrawRectangle((int)sx + 3, (int)sy - 1, 10, 2, (Color){60, 10, 14, 255});
                DrawRectangle((int)sx + 3, (int)sy - 1, 10 * e->hp / ENEMY_MAX_HP, 2, (Color){230, 60, 70, 255});
            }
        }
    }

    /* layer 4: effects */
    if (w->player.attack_timer > 0.0f) {
        draw_slash(&w->player);
    }
    for (int i = 0; i < MAX_PARTICLES; i++) {
        const Particle *q = &w->particles[i];
        if (q->life <= 0.0f) {
            continue;
        }
        float f = q->life / q->max_life;
        int size = f > 0.5f ? 2 : 1;
        DrawRectangle((int)(q->pos.x - (float)off_x), (int)(q->pos.y - (float)off_y), size, size,
                      (Color){q->r, q->g, q->b, (unsigned char)(255.0f * f)});
    }
}

void engine_draw_debug(const World *w)
{
    const Player *p = &w->player;
    DrawRectangleLines((int)(p->pos.x - 5.0f) - off_x, (int)(p->pos.y - 5.0f) - off_y, 10, 10, (Color){0, 255, 0, 255});
    int alive = 0;
    for (int i = 0; i < w->enemy_count; i++) {
        const Enemy *e = &w->enemies[i];
        if (e->alive) {
            alive++;
            DrawRectangleLines((int)(e->pos.x - 5.0f) - off_x, (int)(e->pos.y - 5.0f) - off_y, 10, 10, (Color){255, 60, 60, 255});
        }
    }
    int parts = 0;
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (w->particles[i].life > 0.0f) {
            parts++;
        }
    }
    DrawRectangle(0, 44, 136, 54, (Color){0, 0, 0, 170});
    DrawText(TextFormat("FPS %d  seed %u", GetFPS(), (unsigned)w->level.seed), 4, 46, 10, (Color){120, 255, 120, 255});
    DrawText(TextFormat("rooms %d  torches %d", w->level.room_count, w->level.torch_count), 4, 58, 10, WHITE);
    DrawText(TextFormat("enemies %d  particles %d", alive, parts), 4, 70, 10, WHITE);
    DrawText(TextFormat("pos %d,%d", (int)p->pos.x, (int)p->pos.y), 4, 82, 10, WHITE);
}

void engine_present(void)
{
    BeginDrawing();
    ClearBackground(BLACK);
    int sw = GetScreenWidth();
    int sh = GetScreenHeight();
    int scale = sw / VIEW_W;
    if (sh / VIEW_H < scale) {
        scale = sh / VIEW_H;
    }
    if (scale < 1) {
        scale = 1;
    }
    Rectangle dst = {(float)((sw - VIEW_W * scale) / 2), (float)((sh - VIEW_H * scale) / 2), (float)(VIEW_W * scale),
                     (float)(VIEW_H * scale)};
    DrawTexturePro(scene.texture, (Rectangle){0.0f, 0.0f, (float)VIEW_W, -(float)VIEW_H}, dst, (Vector2){0.0f, 0.0f}, 0.0f,
                   WHITE);
    EndDrawing();
}
