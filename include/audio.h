#ifndef AUDIO_H
#define AUDIO_H

#include <stdint.h>

/* Owner: Anurag. Sound effects are synthesised in code, so no audio files are needed. */

void audio_init(void);
void audio_shutdown(void);
void audio_update(void);
void audio_events(uint32_t events);

#endif
