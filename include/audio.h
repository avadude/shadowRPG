#ifndef AUDIO_H
#define AUDIO_H

#include <stdbool.h>
#include <stdint.h>

#include "types.h"

/* File-based audio loaded from assets/ (no synthesized audio). */

void audio_init(void);
void audio_shutdown(void);
void audio_update(GameState state, int floor, bool moving);
void audio_events(uint32_t events);
void audio_stop_end_tracks(void);

#endif
