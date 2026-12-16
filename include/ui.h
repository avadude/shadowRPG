#ifndef UI_H
#define UI_H

#include "raylib.h"
#include "types.h"

/* Owner: Anurag. Everything is drawn in the 320x180 virtual resolution. */

void ui_text(const char *text, int x, int y, int size, Color c);
void ui_text_center(const char *text, int y, int size, Color c);
void ui_draw_title(float t);
void ui_draw_title_hd(float t);
void ui_draw_hud(const World *w, float t, bool show_minimap);
void ui_draw_pause(void);
void ui_draw_gameover(const World *w, float t);
void ui_draw_victory(const World *w, float t);

#endif
