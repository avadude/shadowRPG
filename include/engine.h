#ifndef ENGINE_H
#define ENGINE_H

#include "types.h"

/* Owner: Avadhut. Virtual-resolution renderer, camera, y-sorted drawing, lightmap. */

void engine_init(void);
void engine_shutdown(void);
void engine_shake(float amount);
void engine_update_camera(const World *w, bool snap, float dt);
void engine_build_lightmap(const World *w, float t); /* call before engine_begin_scene */
void engine_begin_scene(void);
void engine_draw_world(const World *w, float t);
void engine_draw_lightmap(void);
void engine_draw_debug(const World *w);
void engine_end_scene(void);
void engine_present_begin(void);
void engine_present_end(void);
Vec2 engine_screen_to_world(float sx, float sy);

#endif
