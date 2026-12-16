#ifndef WORLD_H
#define WORLD_H

#include "types.h"

/* BSP dungeon, Floor 2 boss arena, chests, ranged bow, flood-fill check. No raylib in here. */

void world_generate(World *w, uint32_t seed);
void world_enter_boss_floor(World *w);
void world_update(World *w, const Input *in, float dt);
bool world_solid_px(const Level *lv, float x, float y);

#endif
