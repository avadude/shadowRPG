#ifndef ART_H
#define ART_H

#include "raylib.h"
#include <stdbool.h>

/* Loads 0x72_DungeonTilesetII_v1.7.png and draws sprites, animations, props, and icons. */

typedef enum {
    SPR_FLOOR_0 = 0,
    SPR_FLOOR_1,
    SPR_FLOOR_2,
    SPR_FLOOR_3,
    SPR_FLOOR_4,
    SPR_FLOOR_5,
    SPR_FLOOR_6,
    SPR_FLOOR_7,
    SPR_WALL_TOP_LEFT,
    SPR_WALL_TOP_MID,
    SPR_WALL_TOP_RIGHT,
    SPR_WALL_LEFT,
    SPR_WALL_MID,
    SPR_WALL_RIGHT,
    SPR_WALL_BANNER_RED,
    SPR_WALL_BANNER_BLUE,
    SPR_WALL_BANNER_YELLOW,
    SPR_WALL_HOLE_1,
    SPR_WALL_HOLE_2,
    SPR_FOUNTAIN_TOP,
    SPR_FOUNTAIN_BLUE_0,
    SPR_FOUNTAIN_BLUE_1,
    SPR_FOUNTAIN_BLUE_2,
    SPR_FOUNTAIN_BASIN_BLUE_0,
    SPR_FOUNTAIN_BASIN_BLUE_1,
    SPR_FOUNTAIN_BASIN_BLUE_2,
    SPR_FOUNTAIN_RED_0,
    SPR_FOUNTAIN_RED_1,
    SPR_FOUNTAIN_RED_2,
    SPR_FOUNTAIN_BASIN_RED_0,
    SPR_FOUNTAIN_BASIN_RED_1,
    SPR_FOUNTAIN_BASIN_RED_2,
    SPR_STAIRS,
    SPR_LADDER,
    SPR_DOOR_FRAME_LEFT,
    SPR_DOOR_FRAME_RIGHT,
    SPR_DOOR_FRAME_TOP,
    SPR_DOOR_CLOSED,
    SPR_DOOR_OPEN,
    SPR_COLUMN,
    SPR_CRATE,
    SPR_SKULL,
    SPR_CHEST_CLOSED,
    SPR_CHEST_MID,
    SPR_CHEST_OPEN,
    SPR_HERO_IDLE_0,
    SPR_HERO_IDLE_1,
    SPR_HERO_IDLE_2,
    SPR_HERO_IDLE_3,
    SPR_HERO_RUN_0,
    SPR_HERO_RUN_1,
    SPR_HERO_RUN_2,
    SPR_HERO_RUN_3,
    SPR_HERO_HIT,
    SPR_CHORT_IDLE_0,
    SPR_CHORT_IDLE_1,
    SPR_CHORT_IDLE_2,
    SPR_CHORT_IDLE_3,
    SPR_CHORT_RUN_0,
    SPR_CHORT_RUN_1,
    SPR_CHORT_RUN_2,
    SPR_CHORT_RUN_3,
    SPR_ORC_IDLE_0,
    SPR_ORC_IDLE_1,
    SPR_ORC_IDLE_2,
    SPR_ORC_IDLE_3,
    SPR_ORC_RUN_0,
    SPR_ORC_RUN_1,
    SPR_ORC_RUN_2,
    SPR_ORC_RUN_3,
    SPR_NECRO_0,
    SPR_NECRO_1,
    SPR_NECRO_2,
    SPR_NECRO_3,
    SPR_BOSS_IDLE_0,
    SPR_BOSS_IDLE_1,
    SPR_BOSS_IDLE_2,
    SPR_BOSS_IDLE_3,
    SPR_BOSS_RUN_0,
    SPR_BOSS_RUN_1,
    SPR_BOSS_RUN_2,
    SPR_BOSS_RUN_3,
    SPR_SWORD,
    SPR_BOW,
    SPR_ARROW,
    SPR_FLASK_RED,
    SPR_HEART_FULL,
    SPR_HEART_EMPTY,
    /* Auxiliary sprites not included in 0x72 sheet (torches & keys) */
    SPR_TORCH_A,
    SPR_TORCH_B,
    SPR_KEY_BOSS,
    SPR_KEY_MAIN,
    SPR_COUNT
} Sprite;

void art_init(void);
void art_shutdown(void);
void art_draw(Sprite s, float x, float y, bool flip, Color tint);
void art_draw_anchored(Sprite s, float cx, float bottom_y, bool flip, Color tint);
void art_draw_rotated(Sprite s, float cx, float cy, float scale, float angle_deg, Color tint);
bool art_has_title_logo(void);
void art_draw_title_logo(float x, float y, float w, float h);

#endif
