/* Generation + simulation test, no window needed. */

#include "world.h"

#include <stdio.h>
#include <stdlib.h>

static World w;

static int count_walkable(const Level *lv)
{
    int n = 0;
    for (int y = 0; y < MAP_H; y++) {
        for (int x = 0; x < MAP_W; x++) {
            if (lv->tiles[y][x] != TILE_WALL) {
                n++;
            }
        }
    }
    return n;
}

int main(void)
{
    const int seeds = 2000;
    int bad = 0;
    long total_rooms = 0;
    long total_enemies = 0;

    for (int s = 1; s <= seeds; s++) {
        world_generate(&w, (uint32_t)s);
        const Level *lv = &w.level;

        if (lv->floor != 1 || lv->room_count < 4 || count_walkable(lv) < 60 || lv->chest_count != 3) {
            bad++;
        }
        /* start, exit, and all 3 chests must sit on walkable tiles */
        if (world_solid_px(lv, lv->start.x, lv->start.y) || world_solid_px(lv, lv->exit_pos.x, lv->exit_pos.y)) {
            bad++;
        }
        for (int c = 0; c < lv->chest_count; c++) {
            if (world_solid_px(lv, lv->chests[c].pos.x, lv->chests[c].pos.y)) {
                bad++;
            }
        }
        total_rooms += lv->room_count;
        total_enemies += w.enemy_count;

        /* simulate 10 seconds of random input (movement, sword, bow) */
        Input in = {0.0f, 0.0f, false, false, {0.0f, 0.0f}};
        for (int step = 0; step < 600; step++) {
            if (step % 30 == 0) {
                in.move_x = (float)(rand() % 3 - 1);
                in.move_y = (float)(rand() % 3 - 1);
            }
            in.attack = (step % 17 == 0);
            in.shoot = (step % 23 == 0);
            world_update(&w, &in, 1.0f / 60.0f);
            w.events = 0;
        }
    }

    /* Verify Floor 2 boss arena generation + simulation */
    world_generate(&w, 42u);
    w.player.has_boss_key = true;
    w.player.has_bow = true;
    world_enter_boss_floor(&w);
    if (w.level.floor != 2 || w.enemy_count != 1 || !w.enemies[0].is_boss ||
        world_solid_px(&w.level, w.level.start.x, w.level.start.y) ||
        world_solid_px(&w.level, w.level.exit_pos.x, w.level.exit_pos.y)) {
        bad++;
    }
    Input boss_in = {0.0f, -1.0f, true, true, {0.0f, -1.0f}};
    for (int step = 0; step < 300; step++) {
        world_update(&w, &boss_in, 1.0f / 60.0f);
        w.events = 0;
    }

    printf("seeds tested: %d (+ Floor 2 Boss Arena)\n", seeds);
    printf("avg rooms: %.1f, avg enemies: %.1f\n", (double)total_rooms / seeds, (double)total_enemies / seeds);
    printf("failures: %d\n", bad);
    printf(bad == 0 ? "PASS\n" : "FAIL\n");
    return bad == 0 ? 0 : 1;
}
