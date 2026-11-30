/* Owner: Anurag.
 * Sound effects are synthesised at start-up (square/noise sweeps), so the demo needs no audio
 * files. If no audio device exists (some WSL setups), every call quietly does nothing. */

#include "audio.h"

#include <math.h>
#include <stdlib.h>

#include "raylib.h"
#include "types.h"

#define RATE 22050
#define PI_F 3.14159265f

enum { SFX_SWING, SFX_HIT, SFX_KILL, SFX_HURT, SFX_KEY, SFX_WIN, SFX_DEAD, SFX_LOCKED, SFX_COUNT };

static bool ready = false;
static Sound sfx[SFX_COUNT];
static Sound drone;

static Sound make_sound(const short *data, int frames)
{
    Wave wave = {.frameCount = (unsigned int)frames,
                 .sampleRate = RATE,
                 .sampleSize = 16,
                 .channels = 1,
                 .data = (void *)data};
    return LoadSoundFromWave(wave); /* raylib copies the samples */
}

static Sound synth(float f0, float f1, float seconds, float noise_mix, float vol)
{
    int frames = (int)(seconds * RATE);
    short *data = (short *)malloc((size_t)frames * sizeof(short));
    if (data == NULL) {
        return (Sound){0};
    }
    float phase = 0.0f;
    for (int i = 0; i < frames; i++) {
        float t = (float)i / (float)frames;
        float f = f0 + (f1 - f0) * t;
        phase += 2.0f * PI_F * f / (float)RATE;
        float tone = sinf(phase) > 0.0f ? 0.5f : -0.5f;
        float noise = (float)GetRandomValue(-1000, 1000) / 1000.0f;
        float env = (1.0f - t) * (1.0f - t);
        float v = (tone * (1.0f - noise_mix) + noise * noise_mix) * env * vol;
        data[i] = (short)(v * 30000.0f);
    }
    Sound s = make_sound(data, frames);
    free(data);
    return s;
}

static Sound make_drone(void)
{
    int frames = RATE * 4; /* whole cycles of every partial fit in 4 s, so it loops cleanly */
    short *data = (short *)malloc((size_t)frames * sizeof(short));
    if (data == NULL) {
        return (Sound){0};
    }
    for (int i = 0; i < frames; i++) {
        float t = (float)i / (float)RATE;
        float swell = 0.5f + 0.5f * sinf(2.0f * PI_F * 0.25f * t);
        float v = sinf(2.0f * PI_F * 55.0f * t) * 0.5f + sinf(2.0f * PI_F * 82.5f * t) * 0.3f +
                  sinf(2.0f * PI_F * 110.0f * t) * 0.15f * swell;
        data[i] = (short)(v * 0.35f * 30000.0f);
    }
    Sound s = make_sound(data, frames);
    free(data);
    return s;
}

void audio_init(void)
{
    InitAudioDevice();
    ready = IsAudioDeviceReady();
    if (!ready) {
        TraceLog(LOG_WARNING, "No audio device: running silent");
        return;
    }
    sfx[SFX_SWING] = synth(900.0f, 300.0f, 0.12f, 0.75f, 0.35f);
    sfx[SFX_HIT] = synth(220.0f, 110.0f, 0.10f, 0.40f, 0.55f);
    sfx[SFX_KILL] = synth(180.0f, 40.0f, 0.28f, 0.50f, 0.60f);
    sfx[SFX_HURT] = synth(160.0f, 70.0f, 0.25f, 0.30f, 0.65f);
    sfx[SFX_KEY] = synth(880.0f, 1320.0f, 0.20f, 0.0f, 0.45f);
    sfx[SFX_WIN] = synth(440.0f, 880.0f, 0.55f, 0.0f, 0.45f);
    sfx[SFX_DEAD] = synth(200.0f, 30.0f, 0.80f, 0.30f, 0.65f);
    sfx[SFX_LOCKED] = synth(120.0f, 100.0f, 0.15f, 0.0f, 0.45f);
    drone = make_drone();
    SetSoundVolume(drone, 0.45f);
}

void audio_shutdown(void)
{
    if (!ready) {
        return;
    }
    for (int i = 0; i < SFX_COUNT; i++) {
        UnloadSound(sfx[i]);
    }
    UnloadSound(drone);
    CloseAudioDevice();
}

void audio_update(void)
{
    if (ready && !IsSoundPlaying(drone)) {
        PlaySound(drone);
    }
}

static void play(int id)
{
    SetSoundPitch(sfx[id], 0.92f + (float)GetRandomValue(0, 16) / 100.0f);
    PlaySound(sfx[id]);
}

void audio_events(uint32_t events)
{
    if (!ready || events == 0u) {
        return;
    }
    if (events & EV_SWING) play(SFX_SWING);
    if (events & EV_HIT) play(SFX_HIT);
    if (events & EV_KILL) play(SFX_KILL);
    if (events & EV_HURT) play(SFX_HURT);
    if (events & EV_KEY) play(SFX_KEY);
    if (events & EV_WIN) play(SFX_WIN);
    if (events & EV_DEAD) play(SFX_DEAD);
    if (events & EV_LOCKED) play(SFX_LOCKED);
}
