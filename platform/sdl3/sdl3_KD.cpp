#include "sdl3_KD.h"

#include "../../ext/stu_compat.h"

#include "Platform.h"

#include "sdl3_PFL.h"

#include <SDL3/SDL.h>



char * Platform_Get_Key_Code_Name(int32_t virtual_key_code);
uint32_t Mod_Xlat(SDL_Keymod smod);
void Kbd_Set_Pressed(int mox_key, uint32_t mox_mod, int pressed);
int Kbd_Is_Pressed(int mox_key, uint32_t modon, uint32_t modoff);



static char sdl3_key_code_name[4096];



/* indexed by scancode; letters are not in it (sdl3_Mox_Key()) */
static int key_xlat[SDL_SCANCODE_COUNT];

static int hw_textinput_active = false;



struct s_KEYBOARD_BUFFER platform_keyboard_buffer;



/* Keyboard_Status() and Read_Key() moved to MoX/src/Keyboard.c */



/*
    Handle/Process Any/All SDL3 Keyboard Events

translate SDL3 scancode to MOX_KEY
SDL3: event.key.key (SDLK_*), event.key.scancode, event.key.mod
*/

/* Letters follow the keyboard layout (key code), all other keys their position (scancode). */
static int sdl3_Mox_Key(SDL_Scancode scancode, SDL_Keycode key_code)
{
    if((key_code >= SDLK_A) && (key_code <= SDLK_Z))
    {
        return MOX_KEY_a + (int)(key_code - SDLK_A);
    }
    return key_xlat[scancode];
}

/* PLAN-Fullscreen.md phases 2, 6 and 7: the window hotkeys. One named table, so the planned
   keymap feature can replace it (and free F11 for the fullscreen toggle).
     Alt+Enter (either Enter key)  fullscreen toggle -- the standard binding */
#define SDL3_WINDOW_HOTKEY_NONE        0
#define SDL3_WINDOW_HOTKEY_FULLSCREEN  1

static const struct
{
    SDL_Keycode key_code;
    SDL_Keymod key_modifiers;  /* any of these held */
    int action;                /* SDL3_WINDOW_HOTKEY_* */
} sdl3_window_hotkeys[] = {
    { SDLK_RETURN,   SDL_KMOD_ALT,  SDL3_WINDOW_HOTKEY_FULLSCREEN },
    { SDLK_KP_ENTER, SDL_KMOD_ALT,  SDL3_WINDOW_HOTKEY_FULLSCREEN },
};

static SDL_Keycode sdl3_window_hotkey_held = SDLK_UNKNOWN;  /* a hotkey's key went down; swallow its release (the modifier may be up by then) */

static int sdl3_Window_Hotkey(SDL_Keycode key_code, SDL_Keymod key_modifiers)
{
    size_t hotkey_index;
    for(hotkey_index = 0; hotkey_index < (sizeof(sdl3_window_hotkeys) / sizeof(sdl3_window_hotkeys[0])); hotkey_index++)
    {
        if(
            (key_code == sdl3_window_hotkeys[hotkey_index].key_code) &&
            ((key_modifiers & sdl3_window_hotkeys[hotkey_index].key_modifiers) != 0)
        )
        {
            return sdl3_window_hotkeys[hotkey_index].action;
        }
    }
    return SDL3_WINDOW_HOTKEY_NONE;
}

void Platform_Keyboard_Event(SDL_Event * sdl3_event)
{
    SDL_Scancode sdl3_scancode = SDL_SCANCODE_UNKNOWN;
    SDL_Keycode sdl3_key_code = 0;
    SDL_Keymod sdl3_key_modifiers = 0;
    int mox_key = 0;
    uint32_t mox_mod = 0;
    char mox_character = 0;
    const char * sdl3_scancode_name = 0;
    const char * sdl3_key_code_name = 0;

    sdl3_scancode = sdl3_event->key.scancode;
    sdl3_key_code = sdl3_event->key.key;
    sdl3_key_modifiers = sdl3_event->key.mod;

    sdl3_scancode_name = SDL_GetScancodeName(sdl3_scancode);
    sdl3_key_code_name = SDL_GetKeyName(sdl3_key_code);

    switch(sdl3_event->type)
    {
        case SDL_EVENT_KEY_DOWN:
        {
            /* CLAUDE: quit is Ctrl+Alt+Shift+Q, all three held. Any one of them used to quit, so a capital Q typed into a name
               quit the game. */
            if(((sdl3_key_modifiers & SDL_KMOD_CTRL) != 0) && ((sdl3_key_modifiers & SDL_KMOD_ALT) != 0) && ((sdl3_key_modifiers & SDL_KMOD_SHIFT) != 0) && (sdl3_key_code == SDLK_Q))
            {
                SDL_Event sdl3_push_event = { 0 };
                sdl3_push_event.type = SDL_EVENT_QUIT;
                SDL_PushEvent(&sdl3_push_event);
            }

            /* PLAN-Fullscreen.md phases 2, 6 and 7: the window hotkeys. Handled here and stopped -- never translated, never queued,
               so the game never sees them and a recording never contains them. Key-repeat does not toggle again. */
            {
                int window_hotkey = sdl3_Window_Hotkey(sdl3_key_code, sdl3_key_modifiers);
                if(window_hotkey != SDL3_WINDOW_HOTKEY_NONE)
                {
                    if(sdl3_event->key.repeat == false)
                    {
                        if(window_hotkey == SDL3_WINDOW_HOTKEY_FULLSCREEN)
                        {
                            sdl3_Toggle_Fullscreen();
                        }
                    }
                    sdl3_window_hotkey_held = sdl3_key_code;
                    break;
                }
            }

            // 1oom  if(!(Platform_Hotkey(sym, smod, c)))
            {
                mox_key = sdl3_Mox_Key(sdl3_scancode, sdl3_key_code);

                /* Read_Key() returns the character if there is one, else the key code, and it needs a letter's character to make Alt+letter
                   of it. The other keys have none: their ASCII codes are not the MoX ones ('\r' is ST_KEY_TAB, not ST_KEY_ENTER). */
                mox_character = ((mox_key >= MOX_KEY_a) && (mox_key <= MOX_KEY_z)) ? (char)mox_key : 0;

                /* ignore printable ASCII range when expecting SDL_EVENT_TEXT_INPUT */
                if(hw_textinput_active && mox_key >= MOX_KEY_SPACE && mox_key <= MOX_KEY_z)
                {
                    mox_key = MOX_KEY_OVERRUN;
                }

                mox_mod = Mod_Xlat(sdl3_key_modifiers);
                if(mox_key != MOX_KEY_UNKNOWN && mox_key < MOX_KEY_OVERRUN)
                {
                    Platform_Keyboard_Buffer_Add_Key_Press(mox_key, mox_mod, mox_character);
                }
                Kbd_Set_Pressed(mox_key, mox_mod, ST_TRUE);
            }
        } break;
        case SDL_EVENT_KEY_UP:
        {
            sdl3_key_code = sdl3_event->key.key;
            sdl3_scancode = sdl3_event->key.scancode;
            sdl3_key_modifiers = sdl3_event->key.mod;
            /* The release of a window hotkey's key is swallowed too (Alt or Ctrl may already be up by then). */
            if((sdl3_window_hotkey_held != SDLK_UNKNOWN) && (sdl3_key_code == sdl3_window_hotkey_held))
            {
                sdl3_window_hotkey_held = SDLK_UNKNOWN;
                break;
            }
            mox_key = sdl3_Mox_Key(sdl3_scancode, sdl3_key_code);
            Kbd_Set_Pressed(mox_key, Mod_Xlat(sdl3_key_modifiers), false);
        } break;
        case SDL_EVENT_TEXT_INPUT:
        if(
            (hw_textinput_active)
            &&
            (sdl3_event->text.text[0] != 0)
        )
        {
            char l_mox_character = sdl3_event->text.text[0];
            SDL_StopTextInput(sdl3_window);
            SDL_StartTextInput(sdl3_window);
            Platform_Keyboard_Buffer_Add_Key_Press(MOX_KEY_UNKNOWN, MOX_MOD_NONE, l_mox_character);
        }
        break;
        default:
        {
            /* No-Op */
        } break;
    }

}


void Platform_Keyboard_Buffer_Clear(void)
{
    platform_keyboard_buffer.key_write = 0;
    platform_keyboard_buffer.key_read = 0;
}

// void Platform_Keyboard_Buffer_Add_Key_Press(SDL_Keysym * sdl3_keysym)
void Platform_Keyboard_Buffer_Add_Key_Press(int mox_key, uint32_t mox_mod, char mox_character)
{
    uint16_t mox_key_num = 0;
    int32_t virtual_key_code = 0;
    uint16_t key_modifiers = 0;
    uint32_t packed_key = 0;

    packed_key = ((uint32_t)mox_key) | mox_mod | (((uint32_t)mox_character) << 8);

    if(mox_key == MOX_KEY_OVERRUN)
    {
        return;
    }

    key_pressed = ST_TRUE;

    platform_keyboard_buffer.packed_key[platform_keyboard_buffer.key_write] = packed_key;

    platform_keyboard_buffer.key_write = ((platform_keyboard_buffer.key_write + 1) % PLATFORM_KEYBOARD_BUFFER_LENGTH);

}

int Platform_Keyboard_Buffer_Pending_Count(void)
{
    return (platform_keyboard_buffer.key_write - platform_keyboard_buffer.key_read + PLATFORM_KEYBOARD_BUFFER_LENGTH) % PLATFORM_KEYBOARD_BUFFER_LENGTH;
}

uint32_t Platform_Keyboard_Buffer_Peek_Latest(void)
{
    if(platform_keyboard_buffer.key_write == platform_keyboard_buffer.key_read)
    {
        return 0;
    }
    return platform_keyboard_buffer.packed_key[(platform_keyboard_buffer.key_write - 1 + PLATFORM_KEYBOARD_BUFFER_LENGTH) % PLATFORM_KEYBOARD_BUFFER_LENGTH];
}

char * Platform_Get_Key_Code_Name(int32_t sdl3_key_code)
{

    memset(sdl3_key_code_name, 0, 4096);

    stu_strcpy(sdl3_key_code_name, SDL_GetKeyName(sdl3_key_code));

    return sdl3_key_code_name;
}


void Hw_Textinput_Start(void)
{
    SDL_StartTextInput(sdl3_window);
    hw_textinput_active = true;
}

void Hw_Textinput_Stop(void)
{
    SDL_StopTextInput(sdl3_window);
    hw_textinput_active = false;
}

void Build_Key_Xlat(void)
{
    memset(key_xlat, 0, sizeof(key_xlat));

    key_xlat[SDL_SCANCODE_BACKSPACE] = MOX_KEY_BACKSPACE;
    key_xlat[SDL_SCANCODE_TAB] = MOX_KEY_TAB;
    key_xlat[SDL_SCANCODE_RETURN] = MOX_KEY_ENTER;
    key_xlat[SDL_SCANCODE_KP_ENTER] = MOX_KEY_ENTER;  /* CLAUDE: the OG Read_Key() maps EKey_NumEnter (E00Dh) to ST_KEY_ENTER, as EKey_Enter (1C0Dh) */
    key_xlat[SDL_SCANCODE_ESCAPE] = MOX_KEY_ESCAPE;

    /* Function keys */
    key_xlat[SDL_SCANCODE_F1] = MOX_KEY_F1;
    key_xlat[SDL_SCANCODE_F2] = MOX_KEY_F2;
    key_xlat[SDL_SCANCODE_F3] = MOX_KEY_F3;
    key_xlat[SDL_SCANCODE_F4] = MOX_KEY_F4;
    key_xlat[SDL_SCANCODE_F5] = MOX_KEY_F5;
    key_xlat[SDL_SCANCODE_F6] = MOX_KEY_F6;
    key_xlat[SDL_SCANCODE_F7] = MOX_KEY_F7;
    key_xlat[SDL_SCANCODE_F8] = MOX_KEY_F8;
    key_xlat[SDL_SCANCODE_F9] = MOX_KEY_F9;
    key_xlat[SDL_SCANCODE_F10] = MOX_KEY_F10;
    key_xlat[SDL_SCANCODE_F11] = MOX_KEY_F11;
    key_xlat[SDL_SCANCODE_F12] = MOX_KEY_F12;

    /* Navigation keys */
    key_xlat[SDL_SCANCODE_INSERT] = MOX_KEY_INSERT;
    key_xlat[SDL_SCANCODE_HOME] = MOX_KEY_HOME;
    key_xlat[SDL_SCANCODE_DELETE] = MOX_KEY_DELETE;
    key_xlat[SDL_SCANCODE_END] = MOX_KEY_END;
    key_xlat[SDL_SCANCODE_RIGHT] = MOX_KEY_RIGHT;
    key_xlat[SDL_SCANCODE_LEFT] = MOX_KEY_LEFT;
    key_xlat[SDL_SCANCODE_DOWN] = MOX_KEY_DOWN;
    key_xlat[SDL_SCANCODE_UP] = MOX_KEY_UP;

    /* Keypad — directional mapping for MoM */
    key_xlat[SDL_SCANCODE_KP_1] = MOX_KEY_LEFTDOWN;
    key_xlat[SDL_SCANCODE_KP_2] = MOX_KEY_DOWN;
    key_xlat[SDL_SCANCODE_KP_3] = MOX_KEY_RIGHTDOWN;
    key_xlat[SDL_SCANCODE_KP_4] = MOX_KEY_LEFT;
    key_xlat[SDL_SCANCODE_KP_6] = MOX_KEY_RIGHT;
    key_xlat[SDL_SCANCODE_KP_7] = MOX_KEY_LEFTUP;
    key_xlat[SDL_SCANCODE_KP_8] = MOX_KEY_UP;
    key_xlat[SDL_SCANCODE_KP_9] = MOX_KEY_RIGHTUP;
}

uint32_t Mod_Xlat(SDL_Keymod sdl3_key_modifiers)
{
    uint32_t mox_mod = 0;
    if(sdl3_key_modifiers & SDL_KMOD_SHIFT ) { mox_mod |= MOX_MOD_SHIFT; }
    if(sdl3_key_modifiers & SDL_KMOD_ALT   ) { mox_mod |= MOX_MOD_ALT;   }
    if(sdl3_key_modifiers & SDL_KMOD_CTRL  ) { mox_mod |= MOX_MOD_CTRL;  }
    return mox_mod;
}

void Kbd_Set_Pressed(int mox_key, uint32_t mox_mod, int pressed)
{

    platform_keyboard_buffer.mox_mod = mox_mod;

    if(
        (mox_key != MOX_KEY_UNKNOWN)
        &&
        (mox_key < MOX_KEY_OVERRUN)
    )
    {
        BOOLVEC_SET(platform_keyboard_buffer.pressed, mox_key, pressed);
    }

}

int Kbd_Is_Pressed(int mox_key, uint32_t modon, uint32_t modoff)
{

    return (((platform_keyboard_buffer.mox_mod & modon) == modon) && ((platform_keyboard_buffer.mox_mod & modoff) == 0) && BOOLVEC_IS1(platform_keyboard_buffer.pressed, mox_key));

}
