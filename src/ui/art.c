/* Owner: Anurag.
 * All pixel art is painted into one 16x16-per-cell atlas at start-up, so the game runs with no
 * asset files. To use a CC0 atlas later, replace art_init() and keep the Sprite enum. */

#include "art.h"

#include <math.h>

#include "art_sprites.h"

static Texture2D atlas;

static unsigned hash2(int x, int y, int s)
{
    unsigned h = (unsigned)x * 374761393u + (unsigned)y * 668265263u + (unsigned)s * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

/* Tile colours are scaled up a little so the room stays readable on a projector. */
static Color rgb(int r, int g, int b)
{
    r = r * 13 / 10;
    g = g * 13 / 10;
    b = b * 13 / 10;
    return (Color){(unsigned char)(r > 255 ? 255 : r), (unsigned char)(g > 255 ? 255 : g),
                   (unsigned char)(b > 255 ? 255 : b), 255};
}

static Color pal(char c)
{
    switch (c) {
    case 'o': return (Color){16, 12, 28, 255};
    case 'c': return (Color){72, 196, 222, 255};
    case 'C': return (Color){34, 124, 152, 255};
    case 's': return (Color){240, 200, 160, 255};
    case 'e': return (Color){24, 16, 32, 255};
    case 'b': return (Color){110, 74, 46, 255};
    case 'w': return (Color){232, 228, 212, 255};
    case 'g': return (Color){150, 156, 170, 255};
    case 'r': return (Color){220, 60, 70, 255};
    case 'd': return (Color){58, 42, 62, 255};
    case 'h': return (Color){255, 170, 170, 255};
    case 'y': return (Color){245, 196, 56, 255};
    case 'Y': return (Color){190, 138, 30, 255};
    case 'i': return (Color){62, 68, 86, 255};
    case 'S': return (Color){74, 74, 98, 255};
    case 'k': return (Color){6, 6, 12, 255};
    case 'a': return (Color){27, 90, 112, 255};
    case 'A': return (Color){42, 127, 153, 255};
    case 'R': return (Color){230, 70, 60, 255};
    default: return (Color){0, 0, 0, 0};
    }
}

static void paint_rows(Image *img, Sprite s, const char *const rows[16])
{
    for (int y = 0; y < 16; y++) {
        for (int x = 0; x < 16; x++) {
            Color c = pal(rows[y][x]);
            if (c.a != 0) {
                ImageDrawPixel(img, (int)s * 16 + x, y, c);
            }
        }
    }
}

static void paint_floor(Image *img, Sprite s, int variant)
{
    for (int y = 0; y < 16; y++) {
        for (int x = 0; x < 16; x++) {
            Color c = rgb(44, 44, 62);
            unsigned h = hash2(x, y, variant) % 100u;
            if (h < 8u) {
                c = rgb(54, 54, 76);
            } else if (h < 15u) {
                c = rgb(38, 38, 54);
            }
            if (x == 0 || y == 0) {
                c = rgb(32, 32, 48); /* slab seam */
            }
            if (variant == 2 && (x + y == 18 || x + y == 19) && x > 4 && x < 12) {
                c = rgb(26, 26, 40); /* crack */
            }
            if (variant == 1 && x > 5 && x < 10 && y > 5 && y < 10 && ((x + y) & 1) == 0) {
                c = rgb(58, 62, 88); /* worn stone */
            }
            ImageDrawPixel(img, (int)s * 16 + x, y, c);
        }
    }
}

static void paint_wall_face(Image *img, Sprite s)
{
    for (int y = 0; y < 16; y++) {
        for (int x = 0; x < 16; x++) {
            int row = y / 4;
            int off = (row & 1) ? 4 : 0;
            bool mortar = (y % 4 == 3) || (((x + off) % 8) == 7);
            Color c;
            if (mortar) {
                c = rgb(24, 24, 38);
            } else {
                int v = (int)(hash2((x + off) / 8, row, 7) % 3u) * 6;
                c = rgb(70 + v, 72 + v, 98 + v);
            }
            if (y == 0) {
                c = rgb(104, 108, 140); /* lit top edge */
            }
            if (y >= 14) {
                c = rgb(44, 44, 66); /* shaded base */
            }
            ImageDrawPixel(img, (int)s * 16 + x, y, c);
        }
    }
}

static void paint_wall_top(Image *img, Sprite s)
{
    for (int y = 0; y < 16; y++) {
        for (int x = 0; x < 16; x++) {
            Color c = rgb(18, 18, 30);
            if (hash2(x, y, 3) % 11u == 0u) {
                c = rgb(26, 26, 42);
            }
            ImageDrawPixel(img, (int)s * 16 + x, y, c);
        }
    }
}

void art_init(void)
{
    Image img = GenImageColor(16 * (int)SPR_COUNT, 16, (Color){0, 0, 0, 0});
    paint_floor(&img, SPR_FLOOR0, 0);
    paint_floor(&img, SPR_FLOOR1, 1);
    paint_floor(&img, SPR_FLOOR2, 2);
    paint_wall_face(&img, SPR_WALL_FACE);
    paint_wall_top(&img, SPR_WALL_TOP);
    paint_rows(&img, SPR_EXIT_LOCKED, SPR_DATA_EXIT_LOCKED);
    paint_rows(&img, SPR_EXIT_OPEN, SPR_DATA_EXIT_OPEN);
    paint_rows(&img, SPR_PLAYER_A, SPR_DATA_PLAYER_A);
    paint_rows(&img, SPR_PLAYER_B, SPR_DATA_PLAYER_B);
    paint_rows(&img, SPR_SKEL_A, SPR_DATA_SKEL_A);
    paint_rows(&img, SPR_SKEL_B, SPR_DATA_SKEL_B);
    paint_rows(&img, SPR_KEY, SPR_DATA_KEY);
    paint_rows(&img, SPR_TORCH_A, SPR_DATA_TORCH_A);
    paint_rows(&img, SPR_TORCH_B, SPR_DATA_TORCH_B);
    paint_rows(&img, SPR_HEART, SPR_DATA_HEART);
    paint_rows(&img, SPR_HEART_EMPTY, SPR_DATA_HEART_EMPTY);
    atlas = LoadTextureFromImage(img);
    SetTextureFilter(atlas, TEXTURE_FILTER_POINT);
    UnloadImage(img);
}

void art_shutdown(void)
{
    UnloadTexture(atlas);
}

void art_draw_region(Sprite s, int w, int h, float x, float y, bool flip, Color tint)
{
    Rectangle src = {(float)((int)s * 16), 0.0f, flip ? -(float)w : (float)w, (float)h};
    Rectangle dst = {floorf(x), floorf(y), (float)w, (float)h};
    DrawTexturePro(atlas, src, dst, (Vector2){0.0f, 0.0f}, 0.0f, tint);
}

void art_draw(Sprite s, float x, float y, bool flip, Color tint)
{
    art_draw_region(s, 16, 16, x, y, flip, tint);
}
