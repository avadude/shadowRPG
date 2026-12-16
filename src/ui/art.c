/* Loads the 0x72 DungeonTilesetII v1.7 sprite atlas from assets/ and renders
 * tiles, props, chests, weapons, and animated 4-frame characters. */

#include "art.h"

#include <math.h>
#include <stddef.h>

#include "art_sprites.h"

typedef struct {
    Rectangle rect;
    bool aux; /* true = stored in aux_atlas (torches & keys), false = 0x72 sheet */
} SpriteRegion;

static Texture2D sheet;
static Texture2D aux_atlas;
static Texture2D title_logo;
static bool sheet_loaded = false;
static bool logo_loaded = false;

static const SpriteRegion REGIONS[SPR_COUNT] = {
    /* Floors (16x16) */
    [SPR_FLOOR_0] = {{16, 64, 16, 16}, false},
    [SPR_FLOOR_1] = {{32, 64, 16, 16}, false},
    [SPR_FLOOR_2] = {{48, 64, 16, 16}, false},
    [SPR_FLOOR_3] = {{16, 80, 16, 16}, false},
    [SPR_FLOOR_4] = {{32, 80, 16, 16}, false},
    [SPR_FLOOR_5] = {{48, 80, 16, 16}, false},
    [SPR_FLOOR_6] = {{16, 96, 16, 16}, false},
    [SPR_FLOOR_7] = {{32, 96, 16, 16}, false},

    /* Walls & trims (16x16) */
    [SPR_WALL_TOP_LEFT] = {{16, 0, 16, 16}, false},
    [SPR_WALL_TOP_MID] = {{32, 0, 16, 16}, false},
    [SPR_WALL_TOP_RIGHT] = {{48, 0, 16, 16}, false},
    [SPR_WALL_LEFT] = {{0, 152, 16, 16}, false},  /* wall_outer_mid_left */
    [SPR_WALL_MID] = {{32, 16, 16, 16}, false},   /* wall_mid brick face */
    [SPR_WALL_RIGHT] = {{16, 152, 16, 16}, false}, /* wall_outer_mid_right */

    /* Wall decals & fountains (16x16) */
    [SPR_WALL_BANNER_RED] = {{16, 32, 16, 16}, false},
    [SPR_WALL_BANNER_BLUE] = {{32, 32, 16, 16}, false},
    [SPR_WALL_BANNER_YELLOW] = {{32, 48, 16, 16}, false},
    [SPR_WALL_HOLE_1] = {{48, 32, 16, 16}, false},
    [SPR_WALL_HOLE_2] = {{48, 48, 16, 16}, false},
    [SPR_FOUNTAIN_TOP] = {{80, 0, 16, 16}, false},
    [SPR_FOUNTAIN_BLUE_0] = {{64, 48, 16, 16}, false},
    [SPR_FOUNTAIN_BLUE_1] = {{80, 48, 16, 16}, false},
    [SPR_FOUNTAIN_BLUE_2] = {{96, 48, 16, 16}, false},
    [SPR_FOUNTAIN_BASIN_BLUE_0] = {{64, 64, 16, 16}, false},
    [SPR_FOUNTAIN_BASIN_BLUE_1] = {{80, 64, 16, 16}, false},
    [SPR_FOUNTAIN_BASIN_BLUE_2] = {{96, 64, 16, 16}, false},
    [SPR_FOUNTAIN_RED_0] = {{64, 16, 16, 16}, false},
    [SPR_FOUNTAIN_RED_1] = {{80, 16, 16, 16}, false},
    [SPR_FOUNTAIN_RED_2] = {{96, 16, 16, 16}, false},
    [SPR_FOUNTAIN_BASIN_RED_0] = {{64, 32, 16, 16}, false},
    [SPR_FOUNTAIN_BASIN_RED_1] = {{80, 32, 16, 16}, false},
    [SPR_FOUNTAIN_BASIN_RED_2] = {{96, 32, 16, 16}, false},

    /* Doors, stairs, props */
    [SPR_STAIRS] = {{80, 192, 16, 16}, false},
    [SPR_LADDER] = {{48, 96, 16, 16}, false},
    [SPR_DOOR_FRAME_LEFT] = {{16, 240, 16, 32}, false},
    [SPR_DOOR_FRAME_RIGHT] = {{64, 240, 16, 32}, false},
    [SPR_DOOR_FRAME_TOP] = {{32, 224, 32, 16}, false},
    [SPR_DOOR_CLOSED] = {{32, 240, 32, 32}, false},
    [SPR_DOOR_OPEN] = {{80, 240, 32, 32}, false},
    [SPR_COLUMN] = {{80, 80, 16, 48}, false},
    [SPR_CRATE] = {{288, 408, 16, 24}, false},
    [SPR_SKULL] = {{288, 432, 16, 16}, false},

    /* Chests (16x16) */
    [SPR_CHEST_CLOSED] = {{304, 416, 16, 16}, false},
    [SPR_CHEST_MID] = {{320, 416, 16, 16}, false},
    [SPR_CHEST_OPEN] = {{336, 416, 16, 16}, false},

    /* Hero: knight_m (16x28) */
    [SPR_HERO_IDLE_0] = {{128, 100, 16, 28}, false},
    [SPR_HERO_IDLE_1] = {{144, 100, 16, 28}, false},
    [SPR_HERO_IDLE_2] = {{160, 100, 16, 28}, false},
    [SPR_HERO_IDLE_3] = {{176, 100, 16, 28}, false},
    [SPR_HERO_RUN_0] = {{192, 100, 16, 28}, false},
    [SPR_HERO_RUN_1] = {{208, 100, 16, 28}, false},
    [SPR_HERO_RUN_2] = {{224, 100, 16, 28}, false},
    [SPR_HERO_RUN_3] = {{240, 100, 16, 28}, false},
    [SPR_HERO_HIT] = {{256, 100, 16, 28}, false},

    /* Terrifying dungeon enemies: Chort, Masked Orc, Necromancer (16x23) */
    [SPR_CHORT_IDLE_0] = {{368, 273, 16, 23}, false},
    [SPR_CHORT_IDLE_1] = {{384, 273, 16, 23}, false},
    [SPR_CHORT_IDLE_2] = {{400, 273, 16, 23}, false},
    [SPR_CHORT_IDLE_3] = {{416, 273, 16, 23}, false},
    [SPR_CHORT_RUN_0] = {{432, 273, 16, 23}, false},
    [SPR_CHORT_RUN_1] = {{448, 273, 16, 23}, false},
    [SPR_CHORT_RUN_2] = {{464, 273, 16, 23}, false},
    [SPR_CHORT_RUN_3] = {{480, 273, 16, 23}, false},

    [SPR_ORC_IDLE_0] = {{368, 153, 16, 23}, false},
    [SPR_ORC_IDLE_1] = {{384, 153, 16, 23}, false},
    [SPR_ORC_IDLE_2] = {{400, 153, 16, 23}, false},
    [SPR_ORC_IDLE_3] = {{416, 153, 16, 23}, false},
    [SPR_ORC_RUN_0] = {{432, 153, 16, 23}, false},
    [SPR_ORC_RUN_1] = {{448, 153, 16, 23}, false},
    [SPR_ORC_RUN_2] = {{464, 153, 16, 23}, false},
    [SPR_ORC_RUN_3] = {{480, 153, 16, 23}, false},

    [SPR_NECRO_0] = {{368, 225, 16, 23}, false},
    [SPR_NECRO_1] = {{384, 225, 16, 23}, false},
    [SPR_NECRO_2] = {{400, 225, 16, 23}, false},
    [SPR_NECRO_3] = {{416, 225, 16, 23}, false},

    /* Boss: big_demon (32x36) */
    [SPR_BOSS_IDLE_0] = {{16, 428, 32, 36}, false},
    [SPR_BOSS_IDLE_1] = {{48, 428, 32, 36}, false},
    [SPR_BOSS_IDLE_2] = {{80, 428, 32, 36}, false},
    [SPR_BOSS_IDLE_3] = {{112, 428, 32, 36}, false},
    [SPR_BOSS_RUN_0] = {{144, 428, 32, 36}, false},
    [SPR_BOSS_RUN_1] = {{176, 428, 32, 36}, false},
    [SPR_BOSS_RUN_2] = {{208, 428, 32, 36}, false},
    [SPR_BOSS_RUN_3] = {{240, 428, 32, 36}, false},

    /* Weapons & UI */
    [SPR_SWORD] = {{323, 10, 10, 21}, false},
    [SPR_BOW] = {{289, 195, 14, 26}, false},
    [SPR_ARROW] = {{324, 202, 7, 21}, false},
    [SPR_FLASK_RED] = {{288, 352, 16, 16}, false},
    [SPR_HEART_FULL] = {{289, 370, 13, 12}, false},
    [SPR_HEART_EMPTY] = {{321, 370, 13, 12}, false},

    /* Auxiliary 16x16 cells in aux_atlas */
    [SPR_TORCH_A] = {{0, 0, 16, 16}, true},
    [SPR_TORCH_B] = {{16, 0, 16, 16}, true},
    [SPR_KEY_BOSS] = {{32, 0, 16, 16}, true},
    [SPR_KEY_MAIN] = {{48, 0, 16, 16}, true},
};

static Color aux_pal(char c, bool crimson)
{
    switch (c) {
    case 'o': return (Color){16, 12, 28, 255};
    case 'c': return (Color){72, 196, 222, 255};
    case 'C': return (Color){34, 124, 152, 255};
    case 'w': return (Color){232, 228, 212, 255};
    case 'b': return (Color){110, 74, 46, 255};
    case 'd': return (Color){58, 42, 62, 255};
    case 'y': return crimson ? (Color){235, 70, 85, 255} : (Color){245, 196, 56, 255};
    case 'Y': return crimson ? (Color){155, 28, 46, 255} : (Color){190, 138, 30, 255};
    default: return (Color){0, 0, 0, 0};
    }
}

static void paint_aux_cell(Image *img, int cell, const char *const rows[16], bool crimson)
{
    for (int y = 0; y < 16; y++) {
        for (int x = 0; x < 16; x++) {
            Color c = aux_pal(rows[y][x], crimson);
            if (c.a != 0) {
                ImageDrawPixel(img, cell * 16 + x, y, c);
            }
        }
    }
}

static const char *find_asset_path(const char *rel, const char *fallback_nested)
{
    const char *p = TextFormat("assets/%s", rel);
    if (FileExists(p)) return p;

    p = TextFormat("../assets/%s", rel);
    if (FileExists(p)) return p;

    p = TextFormat("../../assets/%s", rel);
    if (FileExists(p)) return p;

    p = TextFormat("%sassets/%s", GetApplicationDirectory(), rel);
    if (FileExists(p)) return p;

    if (fallback_nested != NULL) {
        p = TextFormat("assets/%s", fallback_nested);
        if (FileExists(p)) return p;
        p = TextFormat("../../assets/%s", fallback_nested);
        if (FileExists(p)) return p;
        p = TextFormat("%sassets/%s", GetApplicationDirectory(), fallback_nested);
        if (FileExists(p)) return p;
    }
    return NULL;
}

void art_init(void)
{
    const char *path = find_asset_path(
        "0x72_DungeonTilesetII_v1.7.png",
        "0x72_DungeonTilesetII_v1.7/0x72_DungeonTilesetII_v1.7/0x72_DungeonTilesetII_v1.7.png");
    if (path != NULL) {
        sheet = LoadTexture(path);
        if (sheet.id != 0) {
            SetTextureFilter(sheet, TEXTURE_FILTER_POINT);
            sheet_loaded = true;
            TraceLog(LOG_INFO, "Loaded sprite sheet: %s", path);

            /* Set runtime taskbar + window icons (16, 32, 48) from Knight hero sprite */
            Image sheet_img = LoadImageFromTexture(sheet);
            Image base = ImageFromImage(sheet_img, (Rectangle){128, 100, 16, 28});
            ImageResizeCanvas(&base, 28, 28, 6, 0, (Color){0, 0, 0, 0});
            Image icons[3];
            static const int sizes[3] = {16, 32, 48};
            for (int i = 0; i < 3; i++) {
                icons[i] = ImageCopy(base);
                ImageResizeNN(&icons[i], sizes[i], sizes[i]);
            }
            SetWindowIcons(icons, 3);
            for (int i = 0; i < 3; i++) {
                UnloadImage(icons[i]);
            }
            UnloadImage(base);
            UnloadImage(sheet_img);
        }
    }
    if (!sheet_loaded) {
        TraceLog(LOG_WARNING, "Failed to find 0x72_DungeonTilesetII_v1.7.png in assets/");
        Image fallback = GenImageColor(512, 512, MAGENTA);
        sheet = LoadTextureFromImage(fallback);
        UnloadImage(fallback);
    }

    const char *logo_path = find_asset_path("game-title-screen-logo.png", NULL);
    if (logo_path != NULL) {
        title_logo = LoadTexture(logo_path);
        if (title_logo.id != 0) {
            GenTextureMipmaps(&title_logo);
            SetTextureFilter(title_logo, TEXTURE_FILTER_TRILINEAR);
            logo_loaded = true;
            TraceLog(LOG_INFO, "Loaded title logo: %s", logo_path);
        }
    }

    Image aux = GenImageColor(64, 16, (Color){0, 0, 0, 0});
    paint_aux_cell(&aux, 0, SPR_DATA_TORCH_A, false);
    paint_aux_cell(&aux, 1, SPR_DATA_TORCH_B, false);
    paint_aux_cell(&aux, 2, SPR_DATA_KEY, true);  /* crimson Boss Room Key */
    paint_aux_cell(&aux, 3, SPR_DATA_KEY, false); /* golden Main Exit Key */
    aux_atlas = LoadTextureFromImage(aux);
    SetTextureFilter(aux_atlas, TEXTURE_FILTER_POINT);
    UnloadImage(aux);
}

void art_shutdown(void)
{
    UnloadTexture(sheet);
    UnloadTexture(aux_atlas);
    if (logo_loaded) {
        UnloadTexture(title_logo);
    }
}

void art_draw(Sprite s, float x, float y, bool flip, Color tint)
{
    const SpriteRegion *r = &REGIONS[s];
    Texture2D tex = r->aux ? aux_atlas : sheet;
    Rectangle src = r->rect;
    if (flip) {
        src.width = -src.width;
    }
    Rectangle dst = {floorf(x), floorf(y), r->rect.width, r->rect.height};
    DrawTexturePro(tex, src, dst, (Vector2){0.0f, 0.0f}, 0.0f, tint);
}

void art_draw_anchored(Sprite s, float cx, float bottom_y, bool flip, Color tint)
{
    const SpriteRegion *r = &REGIONS[s];
    art_draw(s, cx - r->rect.width * 0.5f, bottom_y - r->rect.height, flip, tint);
}

void art_draw_rotated(Sprite s, float cx, float cy, float scale, float angle_deg, Color tint)
{
    const SpriteRegion *r = &REGIONS[s];
    Texture2D tex = r->aux ? aux_atlas : sheet;
    float dw = r->rect.width * scale;
    float dh = r->rect.height * scale;
    Rectangle dst = {floorf(cx), floorf(cy), dw, dh};
    Vector2 origin = {dw * 0.5f, dh * 0.5f};
    DrawTexturePro(tex, r->rect, dst, origin, angle_deg, tint);
}

bool art_has_title_logo(void)
{
    return logo_loaded;
}

void art_draw_title_logo(float x, float y, float w, float h)
{
    if (!logo_loaded) {
        return;
    }
    Rectangle src = {0.0f, 0.0f, (float)title_logo.width, (float)title_logo.height};
    Rectangle dst = {x, y, w, h};
    DrawTexturePro(title_logo, src, dst, (Vector2){0.0f, 0.0f}, 0.0f, WHITE);
}
