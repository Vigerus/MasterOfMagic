/*
    WIZARDS.EXE
        ovr147
*/
#ifndef MOVEPATH_H
#define MOVEPATH_H

#include "MOX_TYPE.h"



#ifdef __cplusplus
extern "C" {
#endif




// drake178: HMP_COSTS
// sizeof:  960h  2400d
#pragma pack(push)
#pragma pack(2)
struct s_MOVE_COST_MAP
{
    /* 0x0000 */ int8_t moves2[WORLD_SIZE];
    /* 0x0960 */
};
#pragma pack(pop)


// drake178: HMP_MAPS
// sizeof:  3840h  14,400
/*
    movement cost per movement mode, in moves2 units
    one *map* per movement mode, as world map - 60x40 - map squares
*/
#pragma pack(push)
#pragma pack(2)
struct s_MOVE_MODE_COST_MAPS
{
    /* 0x0000 */ struct s_MOVE_COST_MAP UU_MvMd;
    /* 0x0960 */ struct s_MOVE_COST_MAP walking;
    /* 0x12C0 */ struct s_MOVE_COST_MAP forester;
    /* 0x1C20 */ struct s_MOVE_COST_MAP mountaineer;
    /* 0x2580 */ struct s_MOVE_COST_MAP swimming;
    /* 0x2EE0 */ struct s_MOVE_COST_MAP sailing;
    /* 0x3840 */
};
#pragma pack(pop)


#ifdef __cplusplus
}
#endif

#endif  /* MOVEPATH_H */
