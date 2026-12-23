#ifndef SDL3_AUDIO_H
#define SDL3_AUDIO_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void sdl3_Audio_Init(void);
void sdl3_Audio_Deinit(void);

/* sdl3_Music.c: xmi_buffer is a whole XMI sound entry, its 16-byte LBX sound header included. */
bool sdl3_Music_Play(const uint8_t * xmi_buffer, uint32_t xmi_size);
void sdl3_Music_Stop(void);

#ifdef __cplusplus
}
#endif

#endif  /* SDL3_AUDIO_H */
