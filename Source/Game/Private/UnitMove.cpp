/*
    WIZARDS.EXE
        ovr071
        ovr148

MoO2
    Module: SHIPMOVE

*/
/*
Movement Points

Movement Types

? Planar Travel ?


Elsewhere, ...
    ? Unit vs. Stack ?
    UNIT_
    STAK_

*/

#include "Util.h"
#include "MOM_DAT.h"
#include "MOX_TYPE.h"
#include "MOX_DEF.h"
#include "MOM_DEF.h"
#include "paragrph.h"
#include "special.h"  /* Path_Wrap() */
#include "EMS.h"

#include "MainScr.h"
#include "UNITTYPE.h"
#include "UnitMove.h"

#include "Combat.h"
#include "COMBINIT.h"
#include "Terrain.h"
#include "OldGamePathfinding.h"

#include <stdlib.h>     /* abs() */
#include <string.h>     /* memcpy(), memset() */






// WZD  dseg:6F76                                                 BEGIN:  ovr148 - Initialized Data

// WZD  dseg:6F76
// ; an index into OvlMovePaths_EMS@
int16_t _ai_move_path_idx = ST_UNDEFINED;

// WZD  dseg:6F76                                                 END:  ovr148 - Initialized Data




/*
    WIZARDS.EXE  ovr071
*/

// WZD o71p01
// drake178: OVL_GetMoveTypes()
/*
    wrapper for Army_Movement_Modes()
    that assumes _unit_stack
*/
void Active_Stack_Movement_Modes(int16_t movement_mode_flags[])
{
    int16_t troops[MAX_STACK] = { 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    int16_t stack_has_no_active_units = 0;
    int16_t troop_count = 0;
    int16_t itr = 0;

    stack_has_no_active_units = ST_TRUE;

    for(itr = 0; (itr < _unit_stack_count) && (stack_has_no_active_units == ST_TRUE); itr++)
    {
        if(_unit_stack[itr].active != ST_FALSE)
        {
            stack_has_no_active_units = ST_FALSE;
        }
    }

    if(stack_has_no_active_units == ST_TRUE)
    {
        for(itr = 0; itr < _unit_stack_count; itr++)
        {
            _unit_stack[itr].active = ST_TRUE;
        }
    }

    troop_count = 0;

    for(itr = 0; itr < _unit_stack_count; itr++)
    {
        if(_unit_stack[itr].active == ST_TRUE)
        {
            troops[troop_count] = _unit_stack[itr].unit_idx;
            troop_count++;
        }
    }

    Army_Movement_Modes(movement_mode_flags, &troops[0], troop_count);

    if(stack_has_no_active_units == ST_TRUE)
    {
        for(itr = 0; itr < _unit_stack_count; itr++)
        {
            _unit_stack[itr].active = ST_FALSE;
        }
    }

}


// WZD o71p02
// drake178: STK_GetMoveTypes()
void Army_Movement_Modes(int16_t movement_mode_flags[], int16_t troops[], int16_t troop_count)
{
    int16_t l_movement_modes_array[6];
    int16_t Swimming_Units;
    int16_t Flying_Units;
    uint32_t item_enchantments;
    int16_t Units_With_Same;
    int16_t unit_type;
    int16_t unit_idx;
    int16_t itr_troops;
    int16_t itr_modes;  // _SI_

    // SCOPY@(sizeof(12), l_movement_modes_array, MoveType_Flags);
    // memcpy(l_movement_modes_array, MoveFlag_Array, 12);
    memcpy(l_movement_modes_array, &movement_modes_array, 12);

    Flying_Units = 0;
    Swimming_Units = 0;

    for(itr_modes = 0; itr_modes < 6; itr_modes++)
    {
        movement_mode_flags[itr_modes] = ST_FALSE;

        Units_With_Same = 0;
        item_enchantments = 0;
        
        for(itr_troops = 0; itr_troops < troop_count; itr_troops++)
        {
            unit_idx = troops[itr_troops];
            unit_type = _UNITS[unit_idx].type;
            item_enchantments = 0;
            if(_UNITS[unit_idx].Hero_Slot != -1)
            {
                item_enchantments = Battle_Unit_Item_Stats(unit_idx, global_battle_unit);
                item_enchantments = global_battle_unit->item_enchantments;
            }

            if((_unit_type_table[unit_type].Move_Flags & l_movement_modes_array[itr_modes]) == MV_FORESTER)
            {
                movement_mode_flags[itr_modes] = ST_TRUE;
            }
            if((_unit_type_table[unit_type].Move_Flags & l_movement_modes_array[itr_modes]) == MV_MOUNTAINEER)
            {
                movement_mode_flags[itr_modes] = ST_TRUE;
            }
            if((_unit_type_table[unit_type].Move_Flags & l_movement_modes_array[itr_modes]) == MV_SAILING)
            {
                movement_mode_flags[itr_modes] = ST_TRUE;
            }

            // if(
            //     ((_unit_type_table[unit_type].Move_Flags & movement_mode_flags[itr_modes]) == MV_FLYING) &&
            //     (_unit_type_table[unit_type].Transport > 0)
            // )
            /* CLAUDE */  /* REBUG */  /* asm: and ax, l_movement_modes_array[si] / cmp ax, MV_FLYING */
            if(
                ((_unit_type_table[unit_type].Move_Flags & l_movement_modes_array[itr_modes]) == MV_FLYING) &&
                (_unit_type_table[unit_type].Transport > 0)
            )
            {
                movement_mode_flags[itr_modes] = ST_TRUE;
            }

            if(
                (l_movement_modes_array[itr_modes] == MV_FORESTER) &&
                (
                    ((_UNITS[unit_idx].enchantments & UE_PATH_FINDING) != 0) ||
                    ((item_enchantments & UE_PATH_FINDING) != 0)
                )
            )
            {
                movement_mode_flags[itr_modes] = ST_TRUE;
            }

            if(
                (l_movement_modes_array[itr_modes] == MV_MOUNTAINEER) &&
                (
                    ((_UNITS[unit_idx].enchantments & UE_PATH_FINDING) != 0) ||
                    ((item_enchantments & UE_PATH_FINDING) != 0)
                )
            )
            {
                movement_mode_flags[itr_modes] = ST_TRUE;
            }

            // if(
            //     (movement_mode_flags[itr_modes] == MV_FLYING) &&
            /* CLAUDE */  /* REBUG */  /* asm: cmp l_movement_modes_array[si], MV_FLYING */
            if(
                (l_movement_modes_array[itr_modes] == MV_FLYING) &&
                (
                    ((_UNITS[unit_idx].enchantments & UE_WIND_WALKING) != 0) ||
                    ((_unit_type_table[unit_type].Abilities & UA_WINDWALKING) != 0)
                )
            )
            {
                movement_mode_flags[itr_modes] = ST_TRUE;
            }

            // if(
            //     (movement_mode_flags[itr_modes] == MV_FLYING) &&
            /* CLAUDE */  /* REBUG */  /* asm: cmp l_movement_modes_array[si], MV_FLYING */
            if(
                (l_movement_modes_array[itr_modes] == MV_FLYING) &&
                ((_UNITS[unit_idx].enchantments & (UE_WIND_WALKING | UE_FLIGHT)) != 0) &&
                (_unit_type_table[unit_type].Transport > 0)
            )
            {
                movement_mode_flags[itr_modes] = ST_TRUE;
            }

            if((_unit_type_table[unit_type].Move_Flags & l_movement_modes_array[itr_modes]) == l_movement_modes_array[itr_modes])
            {
                Units_With_Same++;

                if(l_movement_modes_array[itr_modes] == MV_SWIMMING)
                {
                    Swimming_Units++;
                }

                if(l_movement_modes_array[itr_modes] == MV_FLYING)
                {
                    Flying_Units++;  // BUGBUG:  drake178: applying this independently of artificial flight means that units that have both count as 2 flyers, and will each allow a ground unit to be carried along
                }

                if(
                    ((_unit_type_table[unit_type].Abilities & UA_NONCORPOREAL) != 0) ||
                    ((_UNITS[unit_idx].enchantments & UE_WRAITH_FORM) != 0) ||
                    ((item_enchantments & UE_WRAITH_FORM) != 0)
                )
                {
                    Units_With_Same--;
                }

                /* OGBUG  (MV_FLYING && Non-Corporeal type) || Wraith Form || item Wraith Form: a Wraith Form unit takes one off Swimming_Units in every mode whose type flag it has, not only in the flying mode */
                /* the explicit parentheses keep the asm's grouping and silence GCC's -Wparentheses; do NOT regroup */
                if(
                    (
                        (l_movement_modes_array[itr_modes] == MV_FLYING)
                        &&
                        ((_unit_type_table[unit_type].Abilities & UA_NONCORPOREAL) != 0)
                    )
                    ||
                    ((_UNITS[unit_idx].enchantments & UE_WRAITH_FORM) != 0)
                    ||
                    ((item_enchantments & UE_WRAITH_FORM) != 0)
                )
                {
                    Swimming_Units--;
                }

            }

            if
            (
                (l_movement_modes_array[itr_modes] == MV_SWIMMING) &&
                (
                    ((_UNITS[unit_idx].enchantments & UE_WATER_WALKING) != 0) ||
                    ((item_enchantments & UE_WATER_WALKING) != 0)
                )
            )
            {
                Units_With_Same++;
                Swimming_Units++;  // BUGBUG:  drake178: natural swimmers with water walking now count as 2
            }

            /* OGBUG  counted separately from Water Walking above: a Water Walking unit that is also Non-Corporeal / Wraith Form adds 2 to Units_With_Same and Swimming_Units, so the 'every unit can cross water' count can be met one unit short */
            if
            (
                (l_movement_modes_array[itr_modes] == MV_SWIMMING) &&
                (
                    ((_unit_type_table[unit_type].Abilities & UA_NONCORPOREAL) != 0) ||
                    ((_UNITS[unit_idx].enchantments & UE_WRAITH_FORM) != 0) ||
                    ((item_enchantments & UE_WRAITH_FORM) != 0)
                )
            )
            {
                Units_With_Same++;
                Swimming_Units++;  // BUGBUG:  drake178: natural swimmers with water walking now count as 2
            }

            if(
                (l_movement_modes_array[itr_modes] == MV_FLYING) &&
                (
                    ((_UNITS[unit_idx].enchantments & (UE_WIND_WALKING | UE_FLIGHT)) != 0) ||
                    ((item_enchantments & (UE_WIND_WALKING | UE_FLIGHT)) != 0) ||
                    ((_UNITS[unit_idx].mutations & CC_FLIGHT) != 0)
                )
            )
            {
                Units_With_Same++;
                Flying_Units++;

                if(
                    ((_UNITS[unit_idx].enchantments & UE_WATER_WALKING) != 0) ||
                    ((item_enchantments & UE_WATER_WALKING) != 0) ||
                    ((_unit_type_table[unit_type].Abilities & UA_NONCORPOREAL) != 0) ||
                    ((_UNITS[unit_idx].enchantments & UE_WRAITH_FORM) != 0) ||
                    ((item_enchantments & UE_WRAITH_FORM) != 0)
                )
                {
                    Swimming_Units--;
                }
                
            }
        }

        if(Units_With_Same >= troop_count)
        {
            movement_mode_flags[itr_modes] = ST_TRUE;
        }

    }

    if((Flying_Units + Swimming_Units) >= troop_count)
    {
        movement_mode_flags[3] = ST_TRUE;
        if(Flying_Units < 1 || Swimming_Units < 1)
        {
            movement_mode_flags[3] = ST_TRUE;
            movement_mode_flags[5] = ST_TRUE;
            if(Flying_Units == 0)
            {
                movement_mode_flags[5] = ST_FALSE;
            }
            if(Swimming_Units == 0)
            {
                movement_mode_flags[3] = ST_FALSE;
            }
        }
    }

    movement_mode_flags[0] = ST_FALSE;

    Units_With_Same = 0;

    for(itr_troops = 0; itr_troops < troop_count; itr_troops++)
    {
        unit_idx = troops[itr_troops];
        unit_type = _UNITS[unit_idx].type;
        if(
            ((_unit_type_table[unit_type].Abilities & UA_NONCORPOREAL) != 0) ||
            ((_UNITS[unit_idx].enchantments & UE_WRAITH_FORM) != 0)  // BUGBUG:  drake178: ignores the item power
            /* || ((item_enchantments & UE_WRAITH_FORM) != 0) */
        )
        {
            Units_With_Same++;
        }
    }

    if(Units_With_Same == troop_count)
    {
        movement_mode_flags[1] = ST_TRUE;
        movement_mode_flags[2] = ST_TRUE;
    }

}


// WZD o71p03
int16_t Unit_Has_AirTravel(int16_t unit_idx)
{
    int16_t unit_type;
    int16_t has_airtravel;

    has_airtravel = ST_FALSE;

    unit_type = _UNITS[unit_idx].type;

    if((_unit_type_table[unit_type].Move_Flags & MV_FLYING) != 0)
    {
        has_airtravel = ST_TRUE;
    }

    
    if(
        ((_UNITS[unit_idx].enchantments & UE_WIND_WALKING) != 0)
        ||
        ((_UNITS[unit_idx].enchantments & UE_FLIGHT) != 0)
    )
    {
        has_airtravel = ST_TRUE;
    }
    
    if( (_UNITS[unit_idx].mutations & CC_FLIGHT) != 0)
    {
        has_airtravel = ST_TRUE;
    }

    return has_airtravel;
}

// WZD o71p04
// TODO  DEDU  warning: bitwise comparrison always evaluates to false
int16_t Unit_Has_WindWalking(int16_t unit_idx)
{
    int16_t has_windwalking;

    has_windwalking = ST_FALSE;

    if(
        ((_UNITS[unit_idx].enchantments & UE_WIND_WALKING) != 0)
        ||
        ((_unit_type_table[_UNITS[unit_idx].type].Abilities & UA_WINDWALKING) != 0)
    )
    {
        has_windwalking = ST_TRUE;
    }

    return has_windwalking;
}


// WZD o71p05
/*
    Movement Mode Sailing
    Movement Mode Swimming
    Unit Enchantment Water Walking
*/
int16_t Unit_Has_WaterTravel(int16_t unit_idx)
{
    int16_t unit_type;
    int16_t has_watertravel;

    has_watertravel = ST_FALSE;

    unit_type = _UNITS[unit_idx].type;

    if((_unit_type_table[unit_type].Move_Flags & MV_SAILING) != 0)
    {
        has_watertravel = ST_TRUE;
    }
    
    if((_unit_type_table[unit_type].Move_Flags & MV_SWIMMING) != 0)
    {
        has_watertravel = ST_TRUE;
    }

    if((_UNITS[unit_idx].enchantments & UE_WATER_WALKING) != 0)
    {
        has_watertravel = ST_TRUE;
    }

    return has_watertravel;
}


// WZD o71p06
/*
    Movement Mode Sailing
*/
int16_t Unit_Has_Sailing(int16_t unit_idx)
{
    int16_t unit_type;
    int16_t has_sailing;

    has_sailing = ST_FALSE;

    unit_type = _UNITS[unit_idx].type;

    if((_unit_type_table[unit_type].Move_Flags & MV_SAILING) != 0)
    {
        has_sailing = ST_TRUE;
    }

    return has_sailing;
}

// WZD o71p07
int16_t Unit_Has_Swimming(int16_t unit_idx)
{
    int16_t has_swimming;
    int16_t unit_type;

    has_swimming = ST_FALSE;

    unit_type = _UNITS[unit_idx].type;

    if( (_unit_type_table[unit_type].Move_Flags & MV_SWIMMING) != 0)
    {
        has_swimming = ST_TRUE;
    }

    if((_UNITS[unit_idx].enchantments & UE_WATER_WALKING) != 0)
    {
        has_swimming = ST_TRUE;
    }

    return has_swimming;
}


// WZD o71p08
int16_t Unit_Has_WindWalkingItem(int16_t unit_idx)
{
/*
proc o71p08_empty_function far
unit_idx= word ptr  6
push    bp
mov     bp, sp
xor     ax, ax
jmp     short $+2
pop     bp
retf
endp o71p08_empty_function
*/
    return ST_FALSE;
}


// WZD o71p09
int16_t Unit_Has_WaterTravel_Item(int16_t unit_idx)
{
// Meh.    uint32_t niu_item_enchantments = 0;
// Meh.    int16_t has_watertravel_item = 0;  // DNE in Dasm

// Meh?    has_watertravel_item = ST_FALSE;

// Meh.    if(_UNITS[unit_idx].Hero_Slot != -1)
// Meh.    {
// Meh.        niu_item_enchantments = Battle_Unit_Item_Stats(unit_idx, global_battle_unit);
// Meh.
// Meh.        if(
// Meh.            ((global_battle_unit->item_enchantments & UE_WIND_WALKING) != 0)
// Meh.            ||
// Meh.            ((global_battle_unit->item_enchantments & UE_FLIGHT) != 0)
// Meh.            )
// Meh.        {
// Meh.            has_watertravel_item = ST_TRUE;
// Meh.        }
// Meh.
// Meh.    }
// Meh.    else
// Meh.    {
// Meh.        has_watertravel_item = ST_FALSE;
// Meh.    }
// Meh.
// Meh.    return has_watertravel_item;

// Meh?    if(
// Meh?        (_UNITS[unit_idx].Hero_Slot == ST_UNDEFINED)
// Meh?        ||
// Meh?        ((niu_item_enchantments = Battle_Unit_Item_Stats(unit_idx, global_battle_unit) & UE_WATER_WALKING) == 0)
// Meh?    )
// Meh?    {
// Meh?        return ST_FALSE;
// Meh?    }
// Meh?    else
// Meh?    {
// Meh?        return ST_TRUE;
// Meh?    }

    if(
        (_UNITS[unit_idx].Hero_Slot == ST_UNDEFINED)
        ||
        ((Battle_Unit_Item_Stats(unit_idx, global_battle_unit) & UE_WATER_WALKING) == 0)
        )
    {
        return ST_FALSE;
    }
    else
    {
        return ST_TRUE;
    }

}


// WZD o71p010
int16_t Unit_Has_AirTravel_Item(int16_t unit_idx)
{
    uint32_t niu_item_enchantments;
    int16_t has_airtravel_item = ST_FALSE;

    if(_UNITS[unit_idx].Hero_Slot != -1)
    {
        niu_item_enchantments = Battle_Unit_Item_Stats(unit_idx, global_battle_unit);

        if(
            ( (global_battle_unit->item_enchantments & UE_WIND_WALKING) != 0) ||
            ( (global_battle_unit->item_enchantments & UE_FLIGHT) != 0)
        )
        {
            has_airtravel_item = ST_TRUE;
        }
    }

    return has_airtravel_item;
}

// WZD o71p011
int16_t Unit_Has_Invisibility(int16_t unit_idx)
{
    int32_t UU_battle_unit_item_enchantments;

    if(_UNITS[unit_idx].Hero_Slot != ST_UNDEFINED)
    {
        UU_battle_unit_item_enchantments = Battle_Unit_Item_Stats(unit_idx, global_battle_unit);
        if((global_battle_unit->item_enchantments & UE_INVISIBILITY) != 0)
        {
            return ST_TRUE;
        }
    }

    if(
        ((_UNITS[unit_idx].enchantments & UE_INVISIBILITY) != 0)
        ||
        ((_unit_type_table[_UNITS[unit_idx].type].Abilities & UA_INVISIBILITY) != 0)
    )
    {
        return ST_TRUE;
    }
    else
    {
        return ST_FALSE;
    }
}

// WZD o71p012
/* OGBUG: does not check hero items */
/**
 * @brief Checks whether a unit currently has the Endurance enchantment.
 *
 * This is a direct unit-enchantment test against @c UE_ENDURANCE on the
 * referenced unit entry in @c _UNITS.
 *
 * @param unit_idx Index of the unit in the global @c _UNITS table.
 *
 * @return @c ST_TRUE when the unit's enchantment bitfield contains
 *         @c UE_ENDURANCE; otherwise @c ST_FALSE.
 */
int16_t Unit_Has_Endurance(int16_t unit_idx)
{
    if((_UNITS[unit_idx].enchantments & UE_ENDURANCE) != 0)
    {
        return ST_TRUE;
    }
    else
    {
        return ST_FALSE;
    }
}


// WZD o71p013
int16_t Unit_Has_PlanarTravel_Item(int16_t unit_idx)
{
    int16_t has_planartravel_item;
    uint32_t niu_item_enchantments;

    if(_UNITS[unit_idx].Hero_Slot != ST_UNDEFINED)
    {

        niu_item_enchantments = Battle_Unit_Item_Stats(unit_idx, global_battle_unit);

        if(
            ( (global_battle_unit->item_enchantments & UE_PLANAR_TRAVEL) != 0)
        )
        {
            has_planartravel_item = ST_TRUE;
        }
        else
        {
            has_planartravel_item = ST_FALSE;
        }
        
    }
    else
    {
        has_planartravel_item = ST_FALSE;
    }

    return has_planartravel_item;
}

// WZD o71p014
/**
 * @brief Determine whether a unit currently has non-corporeal movement.
 *
 * Performs the full overland check for non-corporeality by testing the unit's
 * innate `UA_NONCORPOREAL` ability, the unit-level `UE_WRAITH_FORM`
 * enchantment, and hero item powers that grant `UE_WRAITH_FORM` after applying
 * item effects into `global_battle_unit`.
 *
 * @param unit_idx Global unit index to evaluate.
 *
 * @return `ST_TRUE` if the unit is naturally non-corporeal or currently gains
 *         Wraith Form from enchantments or hero items; otherwise `ST_FALSE`.
 *
 * @note Hero item powers are only checked when the unit occupies a valid hero
 *       slot.
 */
/* NOTE: this is an actual FULL check, considering natural ability, wraith form enchantment, and item powers */
/* NOTE: AI_Stacks_Wartime_Ocean_Movement_And_Cleanup() considers this to mean 'Seafaring' */
int16_t Unit_Has_NonCorporeal(int16_t unit_idx)
{
    uint32_t niu_item_enchantments = 0;
    int16_t unit_type = 0;
    unit_type = _UNITS[unit_idx].type;
    if((_unit_type_table[unit_type].Abilities & UA_NONCORPOREAL) != 0)
    {
        return ST_TRUE;
    }
    if((_UNITS[unit_idx].enchantments & UE_WRAITH_FORM) != 0)
    {
        return ST_TRUE;
    }
    if(_UNITS[unit_idx].Hero_Slot != ST_UNDEFINED)
    {
        niu_item_enchantments = Battle_Unit_Item_Stats(unit_idx, global_battle_unit);
        if((global_battle_unit->item_enchantments & UE_WRAITH_FORM) != 0)
        {
            return ST_TRUE;
        }
    }
    return ST_FALSE;
}



/*
    WIZARDS.EXE  ovr148
*/

// WZD o148p01
// UU_OVL_Return_2()
int16_t o148p01_empty_function(void)
{
/*
push    bp
mov     bp, sp
mov     ax, 2
jmp     short $+2
pop     bp
ret                                             ; retf after assembly (the -S artifact in the codegen doc)
*/
    return 2;
}


// WZD o148p03
// STK_GetPath()
/*
¿ start of overland move-mode/path / pathfinding ?

    populates path, x's, y's, and cost's
    returns path length

    Return:
        int16_t movepath_length
            ¿ count of map sqaures from source to destion ?
            returns 0 if the terrain or Update_MovePathMap() determine the destion map square is *impassible*
    
    "Army", not "Stack" - takes troop_count, doesn't touch _unit_stack, _unit_stack_count
    ¿ Units_Move_Path() ?

    ¿ UU_PathingVar1:  debug counter for movement path cache hits ?
    ¿ UU_PathingVar2:  debug counter for movement path cache misses ?
    // WZD dseg:CA8A  UU_PathingVar1 dw 0
    // WZD dseg:CA8C  UU_PathingVar2 dw 0
    dbg_ai_move_path_cache_hits
    dbg_ai_move_path_cache_misses
    DEDUCE: ¿ the usage here, incrementing without initializing, is another clue that variables initialized to zero can/do get put in the Uninitialized Data Data Segment ?

*/
int16_t Make_Move_Path(int16_t MvMd_0, int16_t MvMd_1, int16_t MvMd_2, int16_t MvMd_3, int16_t MvMd_4, int16_t MvMd_5, int16_t src_wx, int16_t src_wy, int16_t dst_wx, int16_t dst_wy, int16_t wp, int8_t mvpth_x[], int8_t mvpth_y[], int8_t mvpth_c[], int16_t use_search_box, int16_t stack_moves2, int16_t boatrider_count, int16_t troop_count, int16_t player_idx)
{
    int16_t itr = 0;

    // use_search_box and stack_moves2 mean nothing: the original overwrites them with ST_TRUE and 8.
    _ai_move_path_idx = ST_UNDEFINED;

    if(player_idx != HUMAN_PLAYER_IDX)
    {
        for(itr = 0; (itr < 140) && (_ai_move_path_table[itr].src_wx != ST_UNDEFINED); itr++)
        {
            if(
                (_ai_move_path_table[itr].src_wx == src_wx)
                &&
                (_ai_move_path_table[itr].srx_wy == src_wy)
                &&
                (_ai_move_path_table[itr].dst_wx == dst_wx)
                &&
                (_ai_move_path_table[itr].dst_wy == dst_wy)
                &&
                (_ai_move_path_table[itr].wp == wp))
            {
                _ai_move_path_idx = itr;
            }
        }
        if(_ai_move_path_idx != ST_UNDEFINED)
        {
            memcpy(&mvpth_x[0], &_ai_move_path_table[_ai_move_path_idx].wx_array[0], _ai_move_path_table[_ai_move_path_idx].length);  /* asm: _fmemcpy(ds:mvpth_x, ...) */
            memcpy(&mvpth_y[0], &_ai_move_path_table[_ai_move_path_idx].wy_array[0], _ai_move_path_table[_ai_move_path_idx].length);
            memcpy(&mvpth_c[0], &_ai_move_path_table[_ai_move_path_idx].cost_array[0], _ai_move_path_table[_ai_move_path_idx].length);
            dbg_ai_move_path_cache_hits++;
            return _ai_move_path_table[_ai_move_path_idx].length;
        }
        else
        {
            dbg_ai_move_path_cache_misses++;
        }
    }

    FMoveAbilities abilities;
    abilities.bForester = (MvMd_1 == ST_TRUE);
    abilities.bMountaineer = (MvMd_2 == ST_TRUE);
    abilities.bSwimming = (MvMd_3 == ST_TRUE);
    abilities.bSailing = (MvMd_4 == ST_TRUE);
    abilities.bFlying = (MvMd_5 == ST_TRUE);

    FMapMoveCosts costs = OldGameBridge::CombineMoveCosts(static_cast<EPlane>(wp), abilities);
    Update_MovePathMap(reinterpret_cast<int8_t *>(costs.data()), boatrider_count, troop_count, wp, player_idx, dst_wx, dst_wy, src_wx, src_wy);

    const FMapSquare from{src_wx, src_wy};
    const FMapSquare to{dst_wx, dst_wy};
    const IMapPathfinder & pathfinder = OldGameBridge::GetMapPathfinder();
    const std::vector<FMapPathStep> path = (player_idx == HUMAN_PLAYER_IDX) ? pathfinder.FindPath(costs, from, to) : pathfinder.FindPathNearby(costs, from, to);
    return OldGameBridge::CopyPath(path, mvpth_x, mvpth_y, mvpth_c);
}


// WZD o148p07
/* GEMINI */
/**
 * Clears the long-range path for a unit on the overland map.
 * This is done by setting the first word (likely the status or length) 
 * of the corresponding MovePath structure to -1.
 * 
 * The function ensures the path index is within the valid range (1 to 139).
 * Note: Index 0 is ignored/treated as invalid.
 */
/*

Loaded_Game_Update()
    / *
        BEGIN:  AI CONT / MOVE
    * /
    for(itr = 0; itr < 100; itr++)
    {
        _ai_move_path_table[itr] = -1;  // DEDU - INF / ST_UNDEFINED?
    }
    _ai_move_path_idx = ST_UNDEFINED;
    ...

*/
void Invalidate_AI_Move_Path(void)
{
    /* OGBUG  the test is > 0, not >= 0: cache record 0 is never invalidated (its src_wx is never set to ST_UNDEFINED), so the path held in record 0 stays valid in the cache */
    if(
        (_ai_move_path_idx > 0)
        &&
        (_ai_move_path_idx < 140)
    )
    {
        _ai_move_path_table[_ai_move_path_idx].src_wx = -1;  // INF / ST_UNDEFINED?
    }
}

// WZD o148p08
/*
OON XREF:
    Stack_Move_To()
...handles all AI / CP / NPC movement on the overland map, including pathfinding and move execution, and calls this function to store the calculated long-range path for a unit.
*/
void Cache_AI_Move_Path(int16_t player_idx, int16_t src_wx, int16_t src_wy, int16_t dst_wx, int16_t dst_wy, int16_t plane, int8_t * wx_array, int8_t * wy_array, int8_t * cost_array)
{
    int16_t duplicate = 0;
    int16_t dst_idx = 0;
    int16_t i = 0;
    int16_t src_idx = 0;
    struct s_AI_MOVE_PATH * path_ptr = NULL;

    /* Only process for AI players */
    if(player_idx == HUMAN_PLAYER_IDX)
    {
        return;
    }

    src_idx = -1;
    dst_idx = -1;
    
    /* Find the source and destination indices within the provided path arrays */
    for(i = 0; i < 35; i++)
    {
        if(wx_array[i] == src_wx && wy_array[i] == src_wy)
        {
            src_idx = i;
        }

        if(wx_array[i] == dst_wx && wy_array[i] == dst_wy)
        {
            dst_idx = i;
        }

        /* Optimization: break if both found */
        if(src_idx != -1 && dst_idx != -1)
        {
            break;
        }
    }

    /* Valid path must contain both points and move forward in the array */
    if(src_idx == -1 || dst_idx == -1 || dst_idx <= src_idx)
    {
        return;
    }

    /* Find an empty slot in the move path table */
    i = 0;
    while((i < 140) && (_ai_move_path_idx == -1))
    {
        if(_ai_move_path_table[i].src_wx == -1)
        {
            _ai_move_path_idx = i;
        }
        i++;
    }

    /* If no empty slot is found, return */
    if(_ai_move_path_idx == -1)
    {
        return;
    }

    /* Check if this specific path is already stored in the table */
    /* OGBUG: ignores the plane ... `_ai_move_path_table[i]->wp == plane` */
    duplicate = ST_FALSE;
    for(i = 0; i < 140; i++)
    {
        if(_ai_move_path_table[i].src_wx == src_wx &&
            _ai_move_path_table[i].srx_wy == src_wy &&
            _ai_move_path_table[i].dst_wx == dst_wx &&
            _ai_move_path_table[i].dst_wy == dst_wy)
        {
            duplicate = ST_TRUE;
            break;
        }
    }

    if(duplicate == ST_TRUE)
    {
        return;
    }

    /* Record the new path into the allocated slot */
    path_ptr = &_ai_move_path_table[_ai_move_path_idx];

    path_ptr->src_wx = src_wx;
    path_ptr->srx_wy = src_wy;
    path_ptr->dst_wx = dst_wx;
    path_ptr->dst_wy = dst_wy;
    path_ptr->wp = plane;
    path_ptr->length = dst_idx - src_idx;

    /* Copy the step coordinates and costs (skipping the source square itself) */
    memcpy(path_ptr->wx_array,   &wx_array[src_idx + 1],   path_ptr->length);
    memcpy(path_ptr->wy_array,   &wy_array[src_idx + 1],   path_ptr->length);
    memcpy(path_ptr->cost_array, &cost_array[src_idx + 1], path_ptr->length);

}
