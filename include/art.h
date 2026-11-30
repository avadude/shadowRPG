#ifndef ART_H
#define ART_H

#include "raylib.h"
#include <stdbool.h>

/* Owner: Anurag. Pixel art built in code at start-up (swap for a CC0 atlas later). */

typedef enum {
    SPR_FLOOR0,
    SPR_FLOOR1,
    SPR_FLOOR2,
    SPR_WALL_FACE,
    SPR_WALL_TOP,
    SPR_EXIT_LOCKED,
    SPR_EXIT_OPEN,
    SPR_PLAYER_A,
    SPR_PLAYER_B,
    SPR_SKEL_A,
    SPR_SKEL_B,
    SPR_KEY,
    SPR_TORCH_A,
    SPR_TORCH_B,
    SPR_HEART,
    SPR_HEART_EMPTY,
    SPR_COUNT
} Sprite;

void art_init(void);
void art_shutdown(void);
void art_draw(Sprite s, float x, float y, bool flip, Color tint);
void art_draw_region(Sprite s, int w, int h, float x, float y, bool flip, Color tint);

#endif
