/* Generation + simulation test, no window needed.
 * Build: gcc -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -Iinclude \
 *            tests/test_worldgen.c src/world/world.c -lm -o build/test_worldgen
 * Run:   ./build/test_worldgen */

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

        if (lv->room_count < 4 || count_walkable(lv) < 60) {
            bad++;
        }
        /* start, key and exit must sit on walkable tiles */
        if (world_solid_px(lv, lv->start.x, lv->start.y) || world_solid_px(lv, lv->key_pos.x, lv->key_pos.y) ||
            world_solid_px(lv, lv->exit_pos.x, lv->exit_pos.y)) {
            bad++;
        }
        total_rooms += lv->room_count;
        total_enemies += w.enemy_count;

        /* simulate 10 seconds of random input to shake out crashes */
        Input in = {0.0f, 0.0f, false};
        for (int step = 0; step < 600; step++) {
            if (step % 30 == 0) {
                in.move_x = (float)(rand() % 3 - 1);
                in.move_y = (float)(rand() % 3 - 1);
            }
            in.attack = (step % 17 == 0);
            world_update(&w, &in, 1.0f / 60.0f);
            w.events = 0;
        }
    }

    printf("seeds tested: %d\n", seeds);
    printf("avg rooms: %.1f, avg enemies: %.1f\n", (double)total_rooms / seeds, (double)total_enemies / seeds);
    printf("failures: %d\n", bad);
    printf(bad == 0 ? "PASS\n" : "FAIL\n");
    return bad == 0 ? 0 : 1;
}
