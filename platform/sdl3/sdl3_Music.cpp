/**
 * sdl3_Music.c — the game's XMI music.
 *
 * SDL3 has no MIDI synthesizer, so a thread plays the XMI events on Windows' built-in one.
 * Other systems have no music.
 */

#include "sdl3_Audio.h"

#include "../../STU/src/STU_LOG.h"

#include <SDL3/SDL.h>

#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>
#endif

#define XMI_TICKS_PER_SECOND  120
#define MAX_PENDING_NOTE_OFFS 64

#define MUSIC_VOLUME      64
#define MUSIC_VOLUME_MAX  128

#define MUSIC_MAX_SLEEP_NS  (10 * SDL_NS_PER_MS)  /* how long stopping can take */

struct s_MUSIC_EVENT
{
    uint32_t tick;
    uint32_t message;  /* as midiOutShortMsg() takes it */
};

struct s_MUSIC_TRACK
{
    struct s_MUSIC_EVENT * events;
    uint32_t event_count;
    uint32_t end_tick;
    bool loops;
};

struct s_NOTE_OFFS
{
    struct s_MUSIC_EVENT pending[MAX_PENDING_NOTE_OFFS];
    int count;
};

static struct s_MUSIC_TRACK music_track = { NULL, 0, 0, false };
static SDL_Thread * music_thread = NULL;
static SDL_AtomicInt music_stop_requested;



/* ========================================================================= */
/*  XMI                                                                      */
/* ========================================================================= */

static uint32_t Get_BE_32(const uint8_t * bytes)
{
    return ((uint32_t)bytes[0] << 24) | ((uint32_t)bytes[1] << 16) | ((uint32_t)bytes[2] << 8) | bytes[3];
}

static void Track_Add_Event(struct s_MUSIC_TRACK * track, uint32_t tick, uint32_t message)
{
    track->events[track->event_count].tick = tick;
    track->events[track->event_count].message = message;
    track->event_count++;
}

/* Add the note-offs due up to `tick`, earliest first. */
static void Track_Add_Note_Offs(struct s_MUSIC_TRACK * track, struct s_NOTE_OFFS * note_offs, uint32_t tick)
{
    while(note_offs->count > 0)
    {
        int earliest = 0;
        for(int itr = 1; itr < note_offs->count; itr++)
        {
            if(note_offs->pending[itr].tick < note_offs->pending[earliest].tick)
            {
                earliest = itr;
            }
        }
        if(note_offs->pending[earliest].tick > tick)
        {
            return;
        }
        Track_Add_Event(track, note_offs->pending[earliest].tick, note_offs->pending[earliest].message);
        note_offs->count--;
        memmove(&note_offs->pending[earliest], &note_offs->pending[earliest + 1], (size_t)(note_offs->count - earliest) * sizeof(note_offs->pending[0]));
    }
}

/* The AIL driver's own controllers, which mean nothing to a General MIDI synthesizer. */
static bool Is_AIL_Controller(uint8_t controller)
{
    return ((controller >= 0x20) && (controller <= 0x2E)) || ((controller >= 0x3A) && (controller <= 0x3F)) || ((controller >= 0x6E) && (controller <= 0x78));
}

/* An XMI event stream: a delay is a run of bytes below 0x80, added up, and a note-on carries its duration instead of a note-off
   following later. Tempo events are ignored: XMI always runs at 120 ticks a second. */
static bool Parse_XMI_Events(const uint8_t * data, uint32_t size, struct s_MUSIC_TRACK * track)
{
    struct s_NOTE_OFFS note_offs;
    const uint8_t * end = data + size;
    uint32_t tick = 0;
    bool for_loop_seen = false;

    note_offs.count = 0;

    while(data < end)
    {
        uint8_t status = *data;
        uint32_t event_size = 3;

        if(status < 0x80)
        {
            tick += status;
            data++;
            continue;
        }

        if(((status & 0xF0) == 0xC0) || ((status & 0xF0) == 0xD0))
        {
            event_size = 2;
        }
        if((uint32_t)(end - data) < event_size)
        {
            return false;
        }

        switch(status & 0xF0)
        {
            case 0x90:
            {
                uint32_t duration = 0;
                uint8_t duration_byte = 0;

                Track_Add_Note_Offs(track, &note_offs, tick);
                Track_Add_Event(track, tick, status | (data[1] << 8) | (data[2] << 16));
                do
                {
                    if(data + event_size >= end)
                    {
                        return false;
                    }
                    duration_byte = data[event_size];
                    duration = (duration << 7) | (duration_byte & 0x7F);
                    event_size++;
                } while((duration_byte & 0x80) != 0);
                if(note_offs.count == MAX_PENDING_NOTE_OFFS)
                {
                    return false;
                }
                note_offs.pending[note_offs.count].tick = tick + SDL_max(duration, 1u);
                note_offs.pending[note_offs.count].message = (status & 0x8F) | (data[1] << 8);
                note_offs.count++;
            } break;

            case 0xB0:
            {
                if(data[1] == 0x74)
                {
                    for_loop_seen = true;
                }
                if(data[1] == 0x75)  /* NEXT/BREAK: the end of the loop. The whole tune is repeated. */
                {
                    track->loops = for_loop_seen;
                    end = data;
                }
                else if(!Is_AIL_Controller(data[1]))
                {
                    Track_Add_Note_Offs(track, &note_offs, tick);
                    Track_Add_Event(track, tick, status | (data[1] << 8) | (data[2] << 16));
                }
            } break;

            case 0xA0:
            case 0xE0:
            {
                Track_Add_Note_Offs(track, &note_offs, tick);
                Track_Add_Event(track, tick, status | (data[1] << 8) | (data[2] << 16));
            } break;

            case 0xC0:
            case 0xD0:
            {
                Track_Add_Note_Offs(track, &note_offs, tick);
                Track_Add_Event(track, tick, status | (data[1] << 8));
            } break;

            default:
            {
                if(status != 0xFF)
                {
                    return false;
                }
                if(data[1] == 0x2F)  /* end of track */
                {
                    end = data;
                }
                event_size += data[2];
                if((data != end) && ((uint32_t)(end - data) < event_size))
                {
                    return false;
                }
            } break;
        }

        if(data != end)
        {
            data += event_size;
        }
    }

    Track_Add_Note_Offs(track, &note_offs, tick);
    while(note_offs.count > 0)  /* notes still held at the end stop with it */
    {
        note_offs.count--;
        Track_Add_Event(track, tick, note_offs.pending[note_offs.count].message);
    }
    track->end_tick = tick;
    return (track->event_count > 0) && (track->end_tick > 0);
}

static void Free_Track(struct s_MUSIC_TRACK * track)
{
    free(track->events);
    memset(track, 0, sizeof(*track));
}

static bool Load_XMI(const uint8_t * xmi, uint32_t xmi_size, struct s_MUSIC_TRACK * track)
{
    uint32_t timbre_size = 0;
    uint32_t events_size = 0;

    memset(track, 0, sizeof(*track));

    if((xmi_size < 0x4E) || (memcmp(&xmi[0x10], "FORM", 4) != 0) || (memcmp(&xmi[0x3E], "TIMB", 4) != 0))
    {
        return false;
    }
    timbre_size = Get_BE_32(&xmi[0x42]);
    if((timbre_size > xmi_size - 0x4E) || (memcmp(&xmi[0x46 + timbre_size], "EVNT", 4) != 0))
    {
        return false;
    }
    events_size = Get_BE_32(&xmi[0x4A + timbre_size]);
    if(events_size > xmi_size - 0x4E - timbre_size)
    {
        return false;
    }

    track->events = (struct s_MUSIC_EVENT *)malloc(((size_t)events_size + 1) * sizeof(struct s_MUSIC_EVENT));  /* the shortest event takes 2 bytes, a note-on and its note-off 4 */
    if(track->events == NULL)
    {
        return false;
    }
    if(!Parse_XMI_Events(&xmi[0x4E + timbre_size], events_size, track))
    {
        Free_Track(track);
        return false;
    }
    return true;
}



/* ========================================================================= */
/*  MIDI out                                                                 */
/* ========================================================================= */

#ifdef _WIN32

static HMIDIOUT midi_out = NULL;

static bool Midi_Open(void)
{
    DWORD volume = (0xFFFF * MUSIC_VOLUME) / MUSIC_VOLUME_MAX;
    MMRESULT result = midiOutOpen(&midi_out, MIDI_MAPPER, 0, 0, CALLBACK_NULL);

    if(result != MMSYSERR_NOERROR)
    {
        LOG_WARN(LOG_CAT_SDL3_AUDIO, "no music: midiOutOpen() failed (%u)", (unsigned int)result);
        midi_out = NULL;
        return false;
    }
    midiOutSetVolume(midi_out, volume | (volume << 16));
    return true;
}

static void Midi_Send(uint32_t message)
{
    midiOutShortMsg(midi_out, message);
}

static void Midi_Close(void)
{
    if(midi_out != NULL)
    {
        midiOutReset(midi_out);
        midiOutClose(midi_out);
        midi_out = NULL;
    }
}

#else

static bool Midi_Open(void)
{
    LOG_DEBUG(LOG_CAT_SDL3_AUDIO, "no music: only Windows has a built-in MIDI synthesizer");
    return false;
}

static void Midi_Send(uint32_t message)
{
    (void)message;
}

static void Midi_Close(void)
{
}

#endif



/* ========================================================================= */
/*  Playback                                                                 */
/* ========================================================================= */

/* Sleep until `tick` of the tune that started at *start_ns. Returns false when the music is to stop. */
static bool Wait_For_Tick(uint64_t * start_ns, uint32_t tick)
{
    uint64_t due_ns = *start_ns + (((uint64_t)tick * SDL_NS_PER_SECOND) / XMI_TICKS_PER_SECOND);

    for(;;)
    {
        uint64_t now_ns = SDL_GetTicksNS();

        if(SDL_GetAtomicInt(&music_stop_requested) != 0)
        {
            return false;
        }
        if(now_ns >= due_ns)
        {
            /* After a long stall (the PC slept, a breakpoint) go on from here instead of rushing through what was missed. */
            if(now_ns - due_ns > SDL_NS_PER_SECOND)
            {
                *start_ns += now_ns - due_ns;
            }
            return true;
        }
        SDL_DelayNS(SDL_min(due_ns - now_ns, (uint64_t)MUSIC_MAX_SLEEP_NS));
    }
}

static int SDLCALL Music_Thread(void * userdata)
{
    uint64_t start_ns = SDL_GetTicksNS();

    (void)userdata;
    do
    {
        for(uint32_t itr = 0; itr < music_track.event_count; itr++)
        {
            if(!Wait_For_Tick(&start_ns, music_track.events[itr].tick))
            {
                return 0;
            }
            Midi_Send(music_track.events[itr].message);
        }
        if(!Wait_For_Tick(&start_ns, music_track.end_tick))
        {
            return 0;
        }
        start_ns += ((uint64_t)music_track.end_tick * SDL_NS_PER_SECOND) / XMI_TICKS_PER_SECOND;
    } while(music_track.loops);

    return 0;
}

void sdl3_Music_Stop(void)
{
    SDL_SetAtomicInt(&music_stop_requested, 1);
    SDL_WaitThread(music_thread, NULL);
    music_thread = NULL;
    Midi_Close();
    Free_Track(&music_track);
}

bool sdl3_Music_Play(const uint8_t * xmi_buffer, uint32_t xmi_size)
{
    sdl3_Music_Stop();

    if(!Load_XMI(xmi_buffer, xmi_size, &music_track))
    {
        LOG_WARN(LOG_CAT_SDL3_AUDIO, "no music: not a valid XMI file (%u bytes)", (unsigned int)xmi_size);
        return false;
    }
    if(!Midi_Open())
    {
        Free_Track(&music_track);
        return false;
    }

    SDL_SetAtomicInt(&music_stop_requested, 0);
    music_thread = SDL_CreateThread(Music_Thread, "Music", NULL);
    if(music_thread == NULL)
    {
        LOG_WARN(LOG_CAT_SDL3_AUDIO, "no music: %s", SDL_GetError());
        sdl3_Music_Stop();
        return false;
    }
    return true;
}
