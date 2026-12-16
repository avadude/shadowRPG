/* Game loop and state machine: fixed 60 Hz simulation, variable-rate rendering. */

#include <stdlib.h>
#include <time.h>

#include "art.h"
#include "audio.h"
#include "engine.h"
#include "raylib.h"
#include "types.h"
#include "ui.h"
#include "world.h"

#define STEP (1.0f / 60.0f)

static World world;

static void start_game(uint32_t seed)
{
    audio_stop_end_tracks();
    world_generate(&world, seed);
    engine_update_camera(&world, true, 0.0f);
#ifdef _WIN32
    TraceLog(LOG_INFO, "Dungeon seed: %u (run 'game.exe %u' to replay it)", (unsigned)world.level.seed,
             (unsigned)world.level.seed);
#else
    TraceLog(LOG_INFO, "Dungeon seed: %u (run './game %u' to replay it)", (unsigned)world.level.seed,
             (unsigned)world.level.seed);
#endif
}

int main(int argc, char **argv)
{
    uint32_t seed = (uint32_t)time(NULL);
    if (argc > 1) {
        seed = (uint32_t)strtoul(argv[1], NULL, 10);
    }

    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
    InitWindow(1280, 720, "Shadow Abyss");
    SetExitKey(KEY_NULL); /* ESC pauses instead of closing */
    SetTargetFPS(60);
    engine_init();
    art_init();
    audio_init();

    GameState state = STATE_TITLE;
    bool debug = false;
    bool minimap = true;
    bool quit = false;
    bool attack_latch = false;
    bool shoot_latch = false;
    Vec2 aim_latch = {0.0f, 0.0f};
    float t = 0.0f;
    float acc = 0.0f;

    world_generate(&world, seed);

    while (!quit && !WindowShouldClose()) {
        float frame = GetFrameTime();
        if (frame > 0.1f) {
            frame = 0.1f;
        }
        t += frame;

        if (IsKeyPressed(KEY_F1)) debug = !debug;
        if (IsKeyPressed(KEY_M)) minimap = !minimap;
        if (IsKeyPressed(KEY_F11)) ToggleBorderlessWindowed();

        switch (state) {
        case STATE_TITLE:
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
                start_game(seed);
                acc = 0.0f;
                attack_latch = false;
                shoot_latch = false;
                state = STATE_PLAY;
            }
            if (IsKeyPressed(KEY_ESCAPE)) quit = true;
            break;

        case STATE_PLAY: {
            if (IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ESCAPE)) {
                state = STATE_PAUSE;
                break;
            }
            if (IsKeyPressed(KEY_R)) {
                seed = world.level.seed + 1u;
                start_game(seed);
                acc = 0.0f;
                attack_latch = false;
                shoot_latch = false;
                break;
            }
            if (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_J)) {
                attack_latch = true;
                aim_latch = (Vec2){0.0f, 0.0f};
            }
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                Vector2 mp = GetMousePosition();
                Vec2 mw = engine_screen_to_world(mp.x, mp.y);
                attack_latch = true;
                aim_latch = (Vec2){mw.x - world.player.pos.x, mw.y - world.player.pos.y};
            }
            if (IsKeyPressed(KEY_K) || IsKeyPressed(KEY_F)) {
                shoot_latch = true;
                aim_latch = (Vec2){0.0f, 0.0f};
            }
            if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
                Vector2 mp = GetMousePosition();
                Vec2 mw = engine_screen_to_world(mp.x, mp.y);
                shoot_latch = true;
                aim_latch = (Vec2){mw.x - world.player.pos.x, mw.y - world.player.pos.y};
            }

            Input in = {0.0f, 0.0f, false, false, {0.0f, 0.0f}};
            if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) in.move_x += 1.0f;
            if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) in.move_x -= 1.0f;
            if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) in.move_y += 1.0f;
            if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) in.move_y -= 1.0f;

            acc += frame;
            while (acc >= STEP) {
                in.attack = attack_latch;
                in.shoot = shoot_latch;
                in.aim = aim_latch;
                attack_latch = false;
                shoot_latch = false;
                world_update(&world, &in, STEP);
                acc -= STEP;
                if (world.player_dead || world.won) break;
            }

            if (world.events & EV_BOSS_ENTER) {
                engine_update_camera(&world, true, 0.0f);
                engine_shake(2.5f);
            }
            if (world.events & EV_HURT) engine_shake(3.0f);
            if (world.events & EV_KILL) engine_shake(2.0f);
            else if (world.events & EV_HIT) engine_shake(1.0f);
            audio_events(world.events);
            world.events = 0;

            if (world.player_dead) state = STATE_OVER;
            else if (world.won) state = STATE_WIN;
            break;
        }

        case STATE_PAUSE:
            if (IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ESCAPE)) state = STATE_PLAY;
            if (IsKeyPressed(KEY_Q)) {
                audio_stop_end_tracks();
                world.level.floor = 1;
                state = STATE_TITLE;
            }
            break;

        case STATE_OVER:
        case STATE_WIN:
            if (IsKeyPressed(KEY_ENTER)) {
                seed = world.level.seed + 1u;
                start_game(seed);
                acc = 0.0f;
                attack_latch = false;
                shoot_latch = false;
                state = STATE_PLAY;
            }
            if (IsKeyPressed(KEY_ESCAPE)) {
                audio_stop_end_tracks();
                world.level.floor = 1;
                state = STATE_TITLE;
            }
            break;
        }

        audio_update(state, world.level.floor, world.player.moving);

        if (state == STATE_TITLE) {
            engine_begin_scene();
            ui_draw_title(t);
            engine_end_scene();
        } else {
            engine_update_camera(&world, false, frame);
            engine_build_lightmap(&world, t);
            engine_begin_scene();
            engine_draw_world(&world, t);
            engine_draw_lightmap();
            ui_draw_hud(&world, t, minimap);
            if (state == STATE_PAUSE) ui_draw_pause();
            if (state == STATE_OVER) ui_draw_gameover(&world, t);
            if (state == STATE_WIN) ui_draw_victory(&world, t);
            if (debug) engine_draw_debug(&world);
            engine_end_scene();
        }
        engine_present_begin();
        if (state == STATE_TITLE) {
            ui_draw_title_hd(t);
        }
        engine_present_end();
    }

    audio_shutdown();
    art_shutdown();
    engine_shutdown();
    CloseWindow();
    return 0;
}
