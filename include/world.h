#ifndef WORLD_H
#define WORLD_H

#include "types.h"

/* Owner: Raunak. BSP dungeon, flood-fill check, player, enemies, combat. No raylib in here. */

void world_generate(World *w, uint32_t seed);
void world_update(World *w, const Input *in, float dt);
bool world_solid_px(const Level *lv, float x, float y);

#endif
