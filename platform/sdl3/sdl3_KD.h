#ifndef SDL3_KD_H
#define SDL3_KD_H

#include <stdint.h>

#include "../include/Platform_Keys.h"

#include "sdl3_PFL.h"

#include <SDL3/SDL.h>



#ifdef __cplusplus
extern "C" {
#endif



/*

*/
void Platform_Keyboard_Event(SDL_Event * sdl3_event);

void Platform_Keyboard_Buffer_Clear(void);

void Platform_Keyboard_Buffer_Add_Key_Press(int mox_key, uint32_t mox_mod, char mox_character);

void Build_Key_Xlat(void);

#ifdef __cplusplus
}
#endif

#endif  /* #define SDL3_KD_H */
