/*
    Lair

    WIZARDS.EXE
        ovr083

BACKGRND.LBX
    LCONFIRM    lair confirm borde
    LCONFIRM    lair bottom w/butt
    LCONFIRM    lair bottom wo/but

NOTE: IDGI, but the FanDom MoM Wiki uses the term "Encounter Zone"
*/

#ifndef LAIR_H
#define LAIR_H

#include "MOX_TYPE.h"

#include "GameEvents.h"
#include "PlayerDecisions.h"



// WZD dseg:4AB4
#ifdef __cplusplus
extern "C" {
#endif

extern char * TBL_EZ_Names[];
extern char music_lbx_file__ovr083[];



// WZD o83p05
// Without guards the answer means nothing and is always yes.
bool Do_Lair_Confirm(const FLairQuestion & question);

// WZD o83p06
void Lair_Treasure_Popup(const FLairReward & reward, int16_t window_y);

// WZD o83p08
void Add_Comma_Or_And(int16_t * size, int16_t count, char * list);

// WZD o83p09
char * An(char * word);

// WZD o83p11
int16_t Lair_Confirm(int16_t UU_lair_confirm_start_x, int16_t UU_lair_confirm_start_y, char * lair_message_box_text, SAMB_ptr lair_confirm_pict, int16_t UU_lair_confirm_pict_x, int16_t UU_lair_confirm_pict_y, int16_t lair_has_guardians, int16_t lair_is_node);

// WZD o83p12
void Lair_Confirm_Draw(void);



#ifdef __cplusplus
}
#endif

#endif  /* LAIR_H */
