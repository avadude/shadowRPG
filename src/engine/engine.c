/* Virtual 320x180 renderer using 0x72 DungeonTilesetII sprites,
 * 4-frame animations, Y-sorted entities/columns, projectiles, and 2D lightmap. */

#include "engine.h"

#include <math.h>

#include "art.h"

#define PI_F 3.14159265f

static RenderTexture2D scene;
static RenderTexture2D lightmap;
static Vec2 cam;
static bool cam_ready = false;
static int off_x = 0;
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
    /* Floor 2 boss lair has a darker crimson/plum ambient tint */
    Color ambient = (w->level.floor == 2) ? (Color){48, 28, 44, 255} : (Color){38, 42, 68, 255};
    ClearBackground(ambient);
    BeginBlendMode(BLEND_ADDITIVE);

    /* Player lantern */
    add_light(w->player.pos, 96.0f + 2.0f * sinf(t * 6.0f), (Color){235, 225, 205, 255});

    /* Torches with flicker */
    for (int i = 0; i < w->level.torch_count; i++) {
        Vec2 p = w->level.torches[i];
        p.y += 10.0f;
        float flick = 6.0f * sinf(t * 9.0f + (float)i * 1.7f) + 3.0f * sinf(t * 23.0f + (float)i);
        Color tc = (w->level.floor == 2) ? (Color){235, 110, 75, 255} : (Color){55, 190, 235, 255};
        add_light(p, 72.0f + flick, tc);
    }

    /* Unopened chests shimmer gold */
    for (int i = 0; i < w->level.chest_count; i++) {
        if (!w->level.chests[i].opened) {
            add_light(w->level.chests[i].pos, 26.0f + 3.0f * sinf(t * 4.5f + (float)i), (Color){185, 145, 50, 255});
        }
    }

    /* Fountain glow */
    for (int i = 0; i < w->level.prop_count; i++) {
        const Prop *pr = &w->level.props[i];
        if (pr->type == PROP_FOUNTAIN_BLUE) {
            add_light(pr->pos, 32.0f + 2.0f * sinf(t * 5.0f), (Color){40, 145, 210, 255});
        } else if (pr->type == PROP_FOUNTAIN_RED) {
            add_light(pr->pos, 36.0f + 3.0f * sinf(t * 5.0f), (Color){210, 60, 50, 255});
        }
    }

    /* Main Exit Key glow when dropped by boss */
    if (w->level.key_spawned && !w->level.key_taken) {
        add_light(w->level.key_pos, 32.0f + 4.0f * sinf(t * 5.5f), (Color){230, 185, 55, 255});
    }

    /* Boss fiery aura & active projectiles */
    for (int i = 0; i < w->enemy_count; i++) {
        if (w->enemies[i].alive && w->enemies[i].is_boss) {
            add_light(w->enemies[i].pos, 52.0f + 5.0f * sinf(t * 7.0f), (Color){210, 55, 45, 255});
        }
    }
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        if (w->projectiles[i].active) {
            Color pc = w->projectiles[i].from_enemy ? (Color){220, 65, 40, 255} : (Color){120, 210, 255, 255};
            add_light(w->projectiles[i].pos, 20.0f, pc);
        }
    }

    bool unlocked = (w->level.floor == 1) ? w->player.has_boss_key : w->player.has_key;
    Color exit_col = unlocked ? (Color){40, 220, 140, 255} : (Color){165, 45, 45, 255};
    add_light(w->level.exit_pos, 38.0f + 4.0f * sinf(t * 4.0f), exit_col);

    EndBlendMode();
    EndTextureMode();
}

/* ---------------------------------------------------------------- scene */

void engine_begin_scene(void)
{
    BeginTextureMode(scene);
    ClearBackground((Color){18, 15, 24, 255});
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

enum { DRAW_PLAYER = 0, DRAW_ENEMY = 1, DRAW_CHEST = 2, DRAW_COLUMN = 3 };

typedef struct {
    float y;
    int kind;
    int index;
} Drawable;

static void draw_shadow(Vec2 p, float rx, float ry)
{
    DrawEllipse((int)(p.x - (float)off_x), (int)(p.y - (float)off_y) + 4, rx, ry, (Color){0, 0, 0, 100});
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

static bool is_floor_tile(const Level *lv, int tx, int ty)
{
    if (tx < 0 || ty < 0 || tx >= MAP_W || ty >= MAP_H) {
        return false;
    }
    return lv->tiles[ty][tx] != TILE_WALL;
}

void engine_draw_world(const World *w, float t)
{
    const Level *lv = &w->level;

    /* layer 1: floor, walls, wall trims, exit stairs/door */
    int tx0 = off_x / TILE_SIZE - 1;
    int ty0 = off_y / TILE_SIZE - 1;
    int tx1 = (off_x + VIEW_W) / TILE_SIZE + 2;
    int ty1 = (off_y + VIEW_H) / TILE_SIZE + 2;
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
                bool floor_s = is_floor_tile(lv, tx, ty + 1);
                bool floor_s2 = is_floor_tile(lv, tx, ty + 2);
                bool floor_e = is_floor_tile(lv, tx + 1, ty);
                bool floor_w = is_floor_tile(lv, tx - 1, ty);
                if (floor_s) {
                    bool wall_l = !is_floor_tile(lv, tx - 1, ty + 1);
                    bool wall_r = !is_floor_tile(lv, tx + 1, ty + 1);
                    Sprite ws = wall_l ? SPR_WALL_LEFT : (wall_r ? SPR_WALL_RIGHT : SPR_WALL_MID);
                    if (ws == SPR_WALL_LEFT || ws == SPR_WALL_RIGHT) {
                        ws = SPR_WALL_MID;
                    }
                    art_draw(ws, sx, sy, false, WHITE);
                } else if (floor_s2) {
                    art_draw(SPR_WALL_TOP_MID, sx, sy, false, WHITE);
                } else if (floor_e) {
                    art_draw(SPR_WALL_LEFT, sx, sy, false, WHITE);
                } else if (floor_w) {
                    art_draw(SPR_WALL_RIGHT, sx, sy, false, WHITE);
                }
            } else {
                unsigned h = (unsigned)(tx * 73856093u ^ ty * 19349663u ^ lv->seed) % 23u;
                Sprite fs = SPR_FLOOR_0;
                if (h < 8u) fs = (Sprite)(SPR_FLOOR_0 + (int)(h % 4u));
                else if (h == 10u) fs = SPR_FLOOR_4;
                else if (h == 13u) fs = SPR_FLOOR_5;
                else if (h == 17u) fs = SPR_FLOOR_6;
                else if (h == 21u) fs = SPR_FLOOR_7;
                art_draw(fs, sx, sy, false, WHITE);

                if (tile == TILE_EXIT) {
                    if (lv->floor == 1) {
                        bool unlocked = w->player.has_boss_key;
                        Color tint = unlocked ? (Color){140, 255, 190, 255} : (Color){220, 120, 120, 255};
                        art_draw(SPR_STAIRS, sx, sy, false, tint);
                    } else {
                        /* Floor 2 main exit door */
                        bool unlocked = w->player.has_key;
                        art_draw(SPR_DOOR_FRAME_LEFT, sx - 16.0f, sy - 16.0f, false, WHITE);
                        art_draw(SPR_DOOR_FRAME_TOP, sx - 8.0f, sy - 32.0f, false, WHITE);
                        art_draw(SPR_DOOR_FRAME_RIGHT, sx + 16.0f, sy - 16.0f, false, WHITE);
                        art_draw(unlocked ? SPR_DOOR_OPEN : SPR_DOOR_CLOSED, sx - 8.0f, sy - 16.0f, false, WHITE);
                    }
                }
            }
        }
    }

    /* layer 2: wall props, fountains, torches, floor skulls/crates, dropped key */
    int f_frame = ((int)(t * 6.0f)) % 3;
    for (int i = 0; i < lv->prop_count; i++) {
        const Prop *pr = &lv->props[i];
        float px = pr->pos.x - 8.0f - (float)off_x;
        float py = pr->pos.y - 8.0f - (float)off_y;
        switch ((PropType)pr->type) {
        case PROP_BANNER_RED: art_draw(SPR_WALL_BANNER_RED, px, py, false, WHITE); break;
        case PROP_BANNER_BLUE: art_draw(SPR_WALL_BANNER_BLUE, px, py, false, WHITE); break;
        case PROP_BANNER_YELLOW: art_draw(SPR_WALL_BANNER_YELLOW, px, py, false, WHITE); break;
        case PROP_WALL_HOLE: art_draw(SPR_WALL_HOLE_1, px, py, false, WHITE); break;
        case PROP_FOUNTAIN_BLUE:
            art_draw((Sprite)(SPR_FOUNTAIN_BLUE_0 + f_frame), px, py - 16.0f, false, WHITE);
            art_draw((Sprite)(SPR_FOUNTAIN_BASIN_BLUE_0 + f_frame), px, py, false, WHITE);
            break;
        case PROP_FOUNTAIN_RED:
            art_draw((Sprite)(SPR_FOUNTAIN_RED_0 + f_frame), px, py - 16.0f, false, WHITE);
            art_draw((Sprite)(SPR_FOUNTAIN_BASIN_RED_0 + f_frame), px, py, false, WHITE);
            break;
        case PROP_SKULL: art_draw(SPR_SKULL, px, py, false, WHITE); break;
        case PROP_CRATE: art_draw(SPR_CRATE, px, py - 8.0f, false, WHITE); break;
        case PROP_COLUMN: break; /* Y-sorted in layer 3 */
        }
    }

    for (int i = 0; i < lv->torch_count; i++) {
        int frame = ((int)(t * 8.0f) + i) & 1;
        art_draw(frame ? SPR_TORCH_A : SPR_TORCH_B, lv->torches[i].x - 8.0f - (float)off_x,
                 lv->torches[i].y - 8.0f - (float)off_y, false, WHITE);
    }

    if (lv->key_spawned && !lv->key_taken) {
        float bob = sinf(t * 4.0f) * 2.0f;
        art_draw(SPR_KEY_MAIN, lv->key_pos.x - 8.0f - (float)off_x, lv->key_pos.y - 8.0f - (float)off_y + bob, false, WHITE);
    }

    /* layer 3: Y-sorted player, enemies, boss, chests, and columns */
    Drawable list[MAX_ENEMIES + MAX_CHESTS + MAX_PROPS + 1];
    int n = 0;
    list[n++] = (Drawable){w->player.pos.y + 5.0f, DRAW_PLAYER, 0};
    for (int i = 0; i < w->enemy_count; i++) {
        if (w->enemies[i].alive) {
            float foot = w->enemies[i].is_boss ? 9.0f : 5.0f;
            list[n++] = (Drawable){w->enemies[i].pos.y + foot, DRAW_ENEMY, i};
        }
    }
    for (int i = 0; i < lv->chest_count; i++) {
        list[n++] = (Drawable){lv->chests[i].pos.y + 6.0f, DRAW_CHEST, i};
    }
    for (int i = 0; i < lv->prop_count; i++) {
        if (lv->props[i].type == PROP_COLUMN) {
            list[n++] = (Drawable){lv->props[i].pos.y + 8.0f, DRAW_COLUMN, i};
        }
    }

    for (int i = 1; i < n; i++) {
        Drawable d = list[i];
        int j = i - 1;
        while (j >= 0 && list[j].y > d.y) {
            list[j + 1] = list[j];
            j--;
        }
        list[j + 1] = d;
    }

    int anim4 = ((int)(t * 8.0f)) & 3;
    for (int i = 0; i < n; i++) {
        if (list[i].kind == DRAW_PLAYER) {
            const Player *p = &w->player;
            draw_shadow(p->pos, 6.0f, 3.0f);
            bool blink = p->iframes > 0.0f && (((int)(p->iframes * 20.0f)) & 1);
            if (!blink) {
                Sprite hs = (p->hurt_timer > 0.0f)
                                ? SPR_HERO_HIT
                                : (p->moving ? (Sprite)(SPR_HERO_RUN_0 + anim4) : (Sprite)(SPR_HERO_IDLE_0 + anim4));
                bool flip = p->face.x < -0.1f;
                art_draw_anchored(hs, p->pos.x - (float)off_x, p->pos.y + 6.0f - (float)off_y, flip, WHITE);

                /* Held sword or bow (scaled to fit hero hand) */
                float wx = p->pos.x - (float)off_x + (flip ? -6.0f : 6.0f);
                float wy = p->pos.y - (float)off_y + 1.0f;
                if (p->use_bow && p->has_bow) {
                    float ang = atan2f(p->face.y, p->face.x) * 180.0f / PI_F;
                    art_draw_rotated(SPR_BOW, wx, wy, 0.56f, ang, WHITE);
                } else {
                    float sw_ang = flip ? -25.0f : 25.0f;
                    if (p->attack_timer > 0.0f) {
                        sw_ang = atan2f(p->face.y, p->face.x) * 180.0f / PI_F + 90.0f;
                    }
                    art_draw_rotated(SPR_SWORD, wx, wy - 1.0f, 0.54f, sw_ang, WHITE);
                }
            }
        } else if (list[i].kind == DRAW_ENEMY) {
            const Enemy *e = &w->enemies[list[i].index];
            Color tint = e->hurt > 0.0f ? (Color){255, 110, 110, 255} : WHITE;
            bool flip = w->player.pos.x < e->pos.x;
            if (e->is_boss) {
                draw_shadow((Vec2){e->pos.x, e->pos.y + 4.0f}, 12.0f, 5.0f);
                Sprite bs = (e->state == ENEMY_CHASE) ? (Sprite)(SPR_BOSS_RUN_0 + anim4) : (Sprite)(SPR_BOSS_IDLE_0 + anim4);
                if (e->charge_timer > 0.0f && e->hurt <= 0.0f) {
                    tint = (Color){255, 180, 140, 255};
                }
                art_draw_anchored(bs, e->pos.x - (float)off_x, e->pos.y + 10.0f - (float)off_y, flip, tint);
            } else {
                draw_shadow(e->pos, 6.0f, 3.0f);
                Sprite es;
                if (e->kind == ENEMY_MASKED_ORC) {
                    es = (e->state == ENEMY_CHASE) ? (Sprite)(SPR_ORC_RUN_0 + anim4) : (Sprite)(SPR_ORC_IDLE_0 + anim4);
                } else if (e->kind == ENEMY_NECRO) {
                    es = (Sprite)(SPR_NECRO_0 + anim4);
                } else {
                    es = (e->state == ENEMY_CHASE) ? (Sprite)(SPR_CHORT_RUN_0 + anim4) : (Sprite)(SPR_CHORT_IDLE_0 + anim4);
                }
                art_draw_anchored(es, e->pos.x - (float)off_x, e->pos.y + 6.0f - (float)off_y, flip, tint);
                if (e->hp < e->max_hp) {
                    int bx = (int)(e->pos.x - (float)off_x) - 5;
                    int by = (int)(e->pos.y - (float)off_y) - 18;
                    DrawRectangle(bx, by, 10, 2, (Color){60, 10, 14, 255});
                    DrawRectangle(bx, by, 10 * e->hp / e->max_hp, 2, (Color){230, 60, 70, 255});
                }
            }
        } else if (list[i].kind == DRAW_CHEST) {
            const Chest *c = &lv->chests[list[i].index];
            Sprite cs = SPR_CHEST_CLOSED;
            if (c->opened) {
                cs = (c->open_anim < 0.5f) ? SPR_CHEST_MID : SPR_CHEST_OPEN;
            }
            draw_shadow(c->pos, 6.0f, 2.5f);
            art_draw(cs, c->pos.x - 8.0f - (float)off_x, c->pos.y - 8.0f - (float)off_y, false, WHITE);
        } else if (list[i].kind == DRAW_COLUMN) {
            const Prop *pr = &lv->props[list[i].index];
            art_draw_anchored(SPR_COLUMN, pr->pos.x - (float)off_x, pr->pos.y + 8.0f - (float)off_y, false, WHITE);
        }
    }

    /* layer 4: projectiles, slash arc, particles, and subtle ambient dust motes */
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        const Projectile *pr = &w->projectiles[i];
        if (!pr->active) {
            continue;
        }
        float px = pr->pos.x - (float)off_x;
        float py = pr->pos.y - (float)off_y;
        if (!pr->from_enemy) {
            if (pr->falling) {
                unsigned char alpha = (unsigned char)(255.0f * (pr->fall_timer / 0.38f));
                art_draw_rotated(SPR_ARROW, px, py, 0.65f, 135.0f, (Color){200, 200, 210, alpha});
            } else {
                float ang = atan2f(pr->vel.y, pr->vel.x) * 180.0f / PI_F + 90.0f;
                art_draw_rotated(SPR_ARROW, px, py, 0.65f, ang, WHITE);
            }
        } else {
            DrawCircle((int)px, (int)py, 4.0f, (Color){220, 50, 35, 220});
            DrawCircle((int)px, (int)py, 2.0f, (Color){255, 210, 110, 255});
        }
    }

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

    /* Ambient floating embers near camera */
    for (int i = 0; i < 12; i++) {
        float ex = fmodf((float)(i * 73) + t * (6.0f + (float)(i % 4) * 2.0f), (float)VIEW_W);
        float ey = fmodf((float)(i * 41) + sinf(t + (float)i) * 8.0f + (float)VIEW_H, (float)VIEW_H);
        Color mc = (lv->floor == 2) ? (Color){255, 110, 80, 90} : (Color){140, 220, 255, 70};
        DrawPixel((int)ex, (int)ey, mc);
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
            int h = e->is_boss ? 9 : 5;
            DrawRectangleLines((int)e->pos.x - h - off_x, (int)e->pos.y - h - off_y, h * 2, h * 2,
                               (Color){255, 60, 60, 255});
        }
    }
    int parts = 0;
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (w->particles[i].life > 0.0f) {
            parts++;
        }
    }
    DrawRectangle(0, 48, 146, 54, (Color){0, 0, 0, 170});
    DrawText(TextFormat("FPS %d  floor %d  seed %u", GetFPS(), w->level.floor, (unsigned)w->level.seed), 4, 50, 10,
             (Color){120, 255, 120, 255});
    DrawText(TextFormat("rooms %d  chests %d", w->level.room_count, w->level.chest_count), 4, 62, 10, WHITE);
    DrawText(TextFormat("enemies %d  particles %d", alive, parts), 4, 74, 10, WHITE);
    DrawText(TextFormat("pos %d,%d", (int)p->pos.x, (int)p->pos.y), 4, 86, 10, WHITE);
}

void engine_present_begin(void)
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
}

void engine_present_end(void)
{
    EndDrawing();
}

Vec2 engine_screen_to_world(float sx, float sy)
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
    float vx = (sx - ox) / (float)scale;
    float vy = (sy - oy) / (float)scale;
    return (Vec2){vx + (float)off_x, vy + (float)off_y};
}
