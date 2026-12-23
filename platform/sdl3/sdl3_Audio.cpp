/**
 * sdl3_Audio.c — Platform_Audio_Play_Sound(): sound effects (VOC) through an SDL3 audio stream.
 * Music (XMI) is in sdl3_Music.c.
 */

#include "../include/Platform.h"
#include "../include/Platform_Capture.h"

#include "sdl3_Audio.h"

#include "../../STU/src/STU_DBG.h"
#include "../../STU/src/STU_LOG.h"

#include <SDL3/SDL.h>

#define SNDMAGSIG         0xDEAF
#define SND_INVALID_FILE  14
#define SOUND_TYPE_XMI    1
#define SOUND_TYPE_VOC    2

#define LBX_SOUND_HEADER_SIZE  16
#define VOC_HEADER_SIZE        26

#define VOC_BLOCK_END         0
#define VOC_BLOCK_VOICE_DATA  1

#define SFX_GAIN  0.75f

#ifdef __cplusplus
extern "C" {
#endif
void Audio_Error__STUB(int16_t error);  /* MoX/src/SOUND.c */
#ifdef __cplusplus
}
#endif

static SDL_AudioDeviceID audio_device = 0;
static SDL_AudioStream * sfx_stream = NULL;

static void SDLCALL Capture_Post_Mix(void * userdata, const SDL_AudioSpec * spec, float * buffer, int buffer_size)
{
    (void)userdata;
    (void)spec;
    if(Platform_Capture_Active())
    {
        Platform_Capture_Audio((const uint8_t *)buffer, buffer_size);
    }
}

void sdl3_Audio_Init(void)
{
    SDL_AudioSpec spec = { SDL_AUDIO_U8, 1, 11025 };

    if(!SDL_InitSubSystem(SDL_INIT_AUDIO))
    {
        LOG_ERROR(LOG_CAT_SDL3_AUDIO, "SDL_InitSubSystem(SDL_INIT_AUDIO) failed: %s", SDL_GetError());
        return;
    }

    audio_device = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, NULL);
    if(audio_device == 0)
    {
        LOG_ERROR(LOG_CAT_SDL3_AUDIO, "SDL_OpenAudioDevice() failed: %s", SDL_GetError());
        return;
    }

    sfx_stream = SDL_CreateAudioStream(&spec, NULL);
    if((sfx_stream == NULL) || !SDL_BindAudioStream(audio_device, sfx_stream))
    {
        LOG_ERROR(LOG_CAT_SDL3_AUDIO, "could not set up the sound effect stream: %s", SDL_GetError());
        SDL_DestroyAudioStream(sfx_stream);
        sfx_stream = NULL;
        return;
    }
    SDL_SetAudioStreamGain(sfx_stream, SFX_GAIN);

    if(SDL_GetAudioDeviceFormat(audio_device, &spec, NULL))
    {
        LOG_INFO(LOG_CAT_SDL3_AUDIO, "audio: %s, %d Hz, %d channels", SDL_GetCurrentAudioDriver(), spec.freq, spec.channels);
        Platform_Capture_Set_Audio_Format(spec.freq, spec.channels, 32, 1);  /* the post-mix buffer is always float */
        SDL_SetAudioPostmixCallback(audio_device, Capture_Post_Mix, NULL);
    }
}

void sdl3_Audio_Deinit(void)
{
    sdl3_Music_Stop();
    SDL_DestroyAudioStream(sfx_stream);
    sfx_stream = NULL;
    SDL_CloseAudioDevice(audio_device);
    audio_device = 0;
}

static bool Play_Voc(const uint8_t * voc, uint32_t voc_size)
{
    uint32_t position = LBX_SOUND_HEADER_SIZE + VOC_HEADER_SIZE;
    bool queued = false;

    if(sfx_stream == NULL)
    {
        return false;
    }

    SDL_ClearAudioStream(sfx_stream);  /* one effect at a time: a new one cuts off the last */

    while((position + 6 <= voc_size) && (voc[position] == VOC_BLOCK_VOICE_DATA))
    {
        const uint8_t * block = &voc[position];
        uint32_t block_size = block[1] | (block[2] << 8) | (block[3] << 16);  /* counts the rate and codec bytes too */
        SDL_AudioSpec spec = { SDL_AUDIO_U8, 1, 1000000 / (256 - block[4]) };

        if((block[5] != 0) || (block_size < 2) || (block_size > voc_size - position - 4))
        {
            LOG_WARN(LOG_CAT_SDL3_AUDIO, "bad VOC block: codec %d, size %u of %u bytes", block[5], (unsigned int)block_size, (unsigned int)(voc_size - position));
            break;
        }
        if(!SDL_SetAudioStreamFormat(sfx_stream, &spec, NULL) || !SDL_PutAudioStreamData(sfx_stream, &block[6], (int)(block_size - 2)))
        {
            LOG_WARN(LOG_CAT_SDL3_AUDIO, "could not queue a sound effect: %s", SDL_GetError());
            break;
        }
        queued = true;
        position += 4 + block_size;
    }
    if((position < voc_size) && (voc[position] != VOC_BLOCK_END) && (voc[position] != VOC_BLOCK_VOICE_DATA))
    {
        LOG_WARN(LOG_CAT_SDL3_AUDIO, "unknown VOC block type %d", voc[position]);
    }

    SDL_FlushAudioStream(sfx_stream);
    return queued;
}

/* Returns 1 if nothing is played. */
int16_t Platform_Audio_Play_Sound(void * sound_buffer, uint32_t sound_buffer_size)
{
    const uint8_t * sound = (const uint8_t *)sound_buffer;
    bool playing = false;

    /* Some shared call sites play sounds that are not loaded yet, e.g. the button clicks on the New Game screens. */
    if((sound == NULL) || (sound_buffer_size < LBX_SOUND_HEADER_SIZE) || ((sound[0] | (sound[1] << 8)) != SNDMAGSIG))
    {
        return 1;
    }

    switch(sound[2] | (sound[3] << 8))
    {
        case SOUND_TYPE_XMI:
        {
            playing = sdl3_Music_Play(sound, sound_buffer_size);
        } break;
        case SOUND_TYPE_VOC:
        {
            playing = Play_Voc(sound, sound_buffer_size);
        } break;
        default:
        {
            STU_DEBUG_BREAK();
            Audio_Error__STUB(SND_INVALID_FILE);
        } break;
    }

    return playing ? -1 : 1;
}
