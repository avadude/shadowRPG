/* 100% file-based audio loaded from assets/ (music streams + sound effects). */

#include "audio.h"

#include <stddef.h>

#include "raylib.h"

enum {
    SFX_SWING = 0,
    SFX_HIT,
    SFX_KILL,
    SFX_HURT,
    SFX_KEY,
    SFX_WIN,
    SFX_DEAD,
    SFX_LOCKED,
    SFX_CHEST,
    SFX_HEAL,
    SFX_BOW,
    SFX_ARROW_WALL,
    SFX_BOSS_ROAR,
    SFX_DOOR_OPEN,
    SFX_FOOTSTEP,
    SFX_COUNT
};

static const char *const SFX_FILES[SFX_COUNT] = {
    [SFX_SWING] = "sworg-swing.mp3",
    [SFX_HIT] = "sword-imapct-skeleton.wav",
    [SFX_KILL] = "enem-kill.mp3",
    [SFX_HURT] = "player-hurt.wav",
    [SFX_KEY] = "key-pickup.wav",
    [SFX_WIN] = "victory.wav",
    [SFX_DEAD] = "player_death_ui_show.ogg",
    [SFX_LOCKED] = "door-locked.wav",
    [SFX_CHEST] = "chest-open.mp3",
    [SFX_HEAL] = "life-heal.wav",
    [SFX_BOW] = "bow-shoot.wav",
    [SFX_ARROW_WALL] = "arrow-wall.wav",
    [SFX_BOSS_ROAR] = "monster-roar.mp3",
    [SFX_DOOR_OPEN] = "bosslevel-door-entrance.wav",
    [SFX_FOOTSTEP] = "footstep.ogg",
};

static const float SFX_VOL[SFX_COUNT] = {
    [SFX_SWING] = 0.55f,
    [SFX_HIT] = 0.50f,
    [SFX_KILL] = 1.00f,
    [SFX_HURT] = 0.75f,
    [SFX_KEY] = 0.75f,
    [SFX_WIN] = 0.85f,
    [SFX_DEAD] = 0.80f,
    [SFX_LOCKED] = 0.65f,
    [SFX_CHEST] = 0.75f,
    [SFX_HEAL] = 0.75f,
    [SFX_BOW] = 0.65f,
    [SFX_ARROW_WALL] = 0.50f,
    [SFX_BOSS_ROAR] = 0.90f,
    [SFX_DOOR_OPEN] = 0.80f,
    [SFX_FOOTSTEP] = 0.34f,
};

enum { TRACK_NONE = 0, TRACK_TITLE = 1, TRACK_BG = 2, TRACK_BOSS = 3 };

static bool ready = false;
static Sound sfx[SFX_COUNT];
static bool sfx_loaded[SFX_COUNT];

static Music title_music;
static Music bg_music;
static Music boss_music;
static bool title_loaded = false;
static bool bg_loaded = false;
static bool boss_loaded = false;
static int active_track = TRACK_NONE;

static const char *resolve_asset(const char *filename)
{
    const char *p = TextFormat("assets/%s", filename);
    if (FileExists(p)) return p;

    p = TextFormat("%sassets/%s", GetApplicationDirectory(), filename);
    if (FileExists(p)) return p;

    p = TextFormat("../assets/%s", filename);
    if (FileExists(p)) return p;

    p = TextFormat("../../assets/%s", filename);
    if (FileExists(p)) return p;

    return NULL;
}

static bool load_music_stream_safe(const char *filename, float volume, Music *out)
{
    const char *path = resolve_asset(filename);
    if (path != NULL) {
        *out = LoadMusicStream(path);
        if (out->frameCount > 0) {
            out->looping = true;
            SetMusicVolume(*out, volume);
            return true;
        }
    }
    TraceLog(LOG_WARNING, "Missing music asset: %s", filename);
    return false;
}

void audio_init(void)
{
    InitAudioDevice();
    ready = IsAudioDeviceReady();
    if (!ready) {
        TraceLog(LOG_WARNING, "No audio device: running silent");
        return;
    }

    for (int i = 0; i < SFX_COUNT; i++) {
        const char *path = resolve_asset(SFX_FILES[i]);
        if (path != NULL) {
            sfx[i] = LoadSound(path);
            if (sfx[i].frameCount > 0) {
                sfx_loaded[i] = true;
                SetSoundVolume(sfx[i], SFX_VOL[i]);
            }
        }
        if (!sfx_loaded[i]) {
            TraceLog(LOG_WARNING, "Missing or unreadable sound asset: %s", SFX_FILES[i]);
        }
    }

    title_loaded = load_music_stream_safe("title-screen-initial.ogg", 0.42f, &title_music);
    bg_loaded = load_music_stream_safe("background.ogg", 0.38f, &bg_music);
    boss_loaded = load_music_stream_safe("boss-music.ogg", 0.42f, &boss_music);
}

void audio_shutdown(void)
{
    if (!ready) {
        return;
    }
    for (int i = 0; i < SFX_COUNT; i++) {
        if (sfx_loaded[i]) {
            UnloadSound(sfx[i]);
        }
    }
    if (title_loaded) UnloadMusicStream(title_music);
    if (bg_loaded) UnloadMusicStream(bg_music);
    if (boss_loaded) UnloadMusicStream(boss_music);
    CloseAudioDevice();
}

void audio_stop_end_tracks(void)
{
    if (!ready) {
        return;
    }
    if (sfx_loaded[SFX_DEAD]) StopSound(sfx[SFX_DEAD]);
    if (sfx_loaded[SFX_WIN]) StopSound(sfx[SFX_WIN]);
}

static void stop_current_music(void)
{
    if (active_track == TRACK_TITLE && title_loaded) StopMusicStream(title_music);
    else if (active_track == TRACK_BG && bg_loaded) StopMusicStream(bg_music);
    else if (active_track == TRACK_BOSS && boss_loaded) StopMusicStream(boss_music);
    active_track = TRACK_NONE;
}

void audio_update(GameState state, int floor, bool moving)
{
    if (!ready) {
        return;
    }

    int target = TRACK_NONE;
    if (state == STATE_TITLE || state == STATE_PAUSE) {
        if (title_loaded) target = TRACK_TITLE;
    } else if (state == STATE_PLAY) {
        if (floor == 2 && boss_loaded) target = TRACK_BOSS;
        else if (bg_loaded) target = TRACK_BG;
    } else if (state == STATE_WIN) {
        if (boss_loaded) target = TRACK_BOSS;
    }

    if (target != active_track) {
        stop_current_music();
        active_track = target;
        if (active_track == TRACK_TITLE && title_loaded) PlayMusicStream(title_music);
        else if (active_track == TRACK_BG && bg_loaded) PlayMusicStream(bg_music);
        else if (active_track == TRACK_BOSS && boss_loaded) PlayMusicStream(boss_music);
    }

    if (active_track == TRACK_TITLE && title_loaded) {
        SetMusicVolume(title_music, state == STATE_PAUSE ? 0.30f : 0.42f);
        UpdateMusicStream(title_music);
    } else if (active_track == TRACK_BG && bg_loaded) {
        UpdateMusicStream(bg_music);
    } else if (active_track == TRACK_BOSS && boss_loaded) {
        UpdateMusicStream(boss_music);
    }

    if (sfx_loaded[SFX_FOOTSTEP]) {
        if (state == STATE_PLAY && moving) {
            if (!IsSoundPlaying(sfx[SFX_FOOTSTEP])) {
                SetSoundPitch(sfx[SFX_FOOTSTEP], 1.48f);
                PlaySound(sfx[SFX_FOOTSTEP]);
            }
        } else if (IsSoundPlaying(sfx[SFX_FOOTSTEP])) {
            StopSound(sfx[SFX_FOOTSTEP]);
        }
    }
}

static void play_sfx(int id, bool detune)
{
    if (!sfx_loaded[id]) {
        return;
    }
    if (detune) {
        SetSoundPitch(sfx[id], 0.93f + (float)GetRandomValue(0, 14) / 100.0f);
    } else {
        SetSoundPitch(sfx[id], 1.0f);
    }
    PlaySound(sfx[id]);
}

void audio_events(uint32_t events)
{
    if (!ready || events == 0u) {
        return;
    }
    if (events & EV_SWING) play_sfx(SFX_SWING, true);
    if (events & EV_HIT) play_sfx(SFX_HIT, true);
    if (events & EV_KILL) play_sfx(SFX_KILL, false);
    if (events & EV_HURT) play_sfx(SFX_HURT, false);
    if (events & EV_KEY) play_sfx(SFX_KEY, false);
    if (events & EV_CHEST) play_sfx(SFX_CHEST, false);
    if (events & EV_HEAL) play_sfx(SFX_HEAL, false);
    if (events & EV_BOW) play_sfx(SFX_BOW, true);
    if (events & EV_ARROW_WALL) play_sfx(SFX_ARROW_WALL, true);
    if (events & EV_DOOR_OPEN) play_sfx(SFX_DOOR_OPEN, false);
    if (events & EV_BOSS_ENTER) play_sfx(SFX_BOSS_ROAR, false);
    if (events & EV_LOCKED) play_sfx(SFX_LOCKED, false);

    if (events & EV_WIN) {
        play_sfx(SFX_WIN, false);
    }
    if (events & EV_DEAD) {
        stop_current_music();
        play_sfx(SFX_DEAD, false);
    }
}
