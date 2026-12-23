#ifndef SDL3_KD_H
#define SDL3_KD_H

#include <stdint.h>

#include "../include/Platform_Keys.h"

#include "sdl3_PFL.h"

#include <SDL3/SDL.h>



#ifdef __cplusplus
extern "C" {
#endif


// static int Platform_Translated_Key(SDL_Keysym * sdl3_keysym);
// static int Platform_Localized_Key(SDL_Keysym * sdl3_keysym);
// static int Platform_Typed_Character(SDL_Keysym * sdl3_keysym);

/*

*/
void Platform_Keyboard_Event(SDL_Event * sdl3_event);

void Platform_Keyboard_Buffer_Clear(void);

// void Platform_Keyboard_Buffer_Add_Key_Press(SDL_Keysym * sdl3_keysym);
void Platform_Keyboard_Buffer_Add_Key_Press(int mox_key, uint32_t mox_mod, char mox_character);
// int Platform_Translate_SDL2_To_SCCC(SDL_Keysym * sdl3_keysym);
// int Platform_Translate_SCCC_To_MOX_KEY(uint16_t sccc);
uint16_t Platform_Translate_Virtual_Key_Code_To_MOX_Key_Num(int32_t virtual_key_code, uint16_t key_modifiers);

void Build_Key_Xlat(void);

#ifdef __cplusplus
}
#endif

#endif  /* #define SDL3_KD_H */
