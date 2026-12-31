/**
 * @file NEXTTURN.c
 * @brief Implements the main strategic next-turn update pipeline.
 *
 * Coordinates the end-of-turn processing for units, cities, players, spell
 * casting, research, diplomacy, AI maintenance, healing, and autosave.
 */
/*
    Next Turn Procedure

    WIZARDS.EXE
        ovr060
        ovr119
        ovr121
        ovr140
        ovr141
*/

#include "Hotseat.h"
#include "STU_DBG.h"
#include "STU_LOG.h"
#include "STU_GD_MoM.h"  /* STU_GD_ONCE(), STU_GD_DO(), STU_GD_Dump_*() */  /* CLAUDE */

#include "Platform.h"  /* Platform_Get_Millies() */
#include "Platform_Perf.h"  /* PERF_CALL() zones -- compiled out unless PERF_INSTRUMENT */

#include "LOADSAVE.h"
#include "MOM_DEF.h"
#include "MOX_DEF.h"
#include "MOX_DAT.h"  /* _screen_seg */
#include "MOX_SET.h"  /* magic_set */
#include "MOX_TYPE.h"
#include "Allocate.h"
#include "GENDRAW.h"
#include "LBX_Load.h"
#include "SOUND.h"
#include "Util.h"       /* Clear_Structure(); Delete_Structure() */
#include "random.h"

#include "AIBUILD.h"
#include "AIDUDES.h"
#include "AISPELL.h"
#include "CITYCALC.h"
#include "City_ovr55.h"
#include "Combat.h"
#include "COMBINIT.h"
#include "EVENTS.h"
#include "Explore.h"
#include "KnownWorld.h"
#include "HIRE.h"
#include "ItemMake.h"
#include "Items.h"
#include "LOADER.h"
#include "Lair.h"
#include "OverSpel.h"
#include "DIPLOMAC.h"
#include "CityScr.h"  /* City_Screen(); */
#include "MainScr.h"
#include "MainScr_Maps.h"
#include "MOM_SCR.h"
#include "NEXTTURN.h"
#include "RACETYPE.h"
#include "REPORT.h"
#include "Spellbook.h"
#include "Spells128.h"
#include "Spells129.h"
#include "Spells130.h"
#include "SPLMASTR.h"
#include "TerrType.h"
#include "Terrain.h"
#include "UNITSTK.h"
#include "UNITTYPE.h"
#include "UnitView.h"
#include "WZD_o059.h"
#include "WZD_o143.h"

#include "stu_compat.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <optional>

#include "Spells132.h"
#include "ItemScrn.h"
#include "SBookScr.h"
#include "OldGameBridgeHelpers.h"
#include "OldGameDecisions.h"
#include "OldGameWizards.h"
#include "OldGameHeroes.h"
#include "OldGameItems.h"
#include "OldGameTowns.h"
#include "OldGameUnits.h"







/*
Claude Code suggested "g_game_over", but I already had "magic_master_idx" in-mind.

*/
/* EOG_HACK */  int16_t magic_master_idx = ST_UNDEFINED;

/*
EOG_HACK  The winner of a conquest game-over: set in Resolve_Wizard_Conquest() exactly where the OG Respawns MAGIC.EXE
(the human conquered or resigned -> the conqueror; every computer player dead -> the human).  Get_Winner() reports it.
Get_Winner() used to infer this from _FORTRESSES[].active, but a banished wizard (Spell of Return pending) has an inactive
fortress too, so every AI overland cast or rebellion during the human's banishment "ended the game" and Next_Turn_Calc()
returned early, skipping the rest of the turn.  The OG never infers it: CP_Is_Dead() counts a fortress-less wizard that
still owns a city as alive.
*/
/* EOG_HACK */  int16_t g_conquest_winner_idx = ST_UNDEFINED;



// WZD dseg:5E92                                                 BEGIN:  ovr119 - Initialized Data

// WZD dseg:5E92
uint32_t RNG_AI_Turn_Seed = 0x2A57;  // 10839d  10101001010111b

// WZD dseg:5E92                                                 END:  ovr119 - Initialized Data



// WZD dseg:CA66                                                 BEGIN: ovr140 - Uninitialized Data

// WZD dseg:CA6A 00 00                                           dw 0
// WZD dseg:CA6C 00 00                                           dw 0
// WZD dseg:CA6E 00 00                                           dw 0
// WZD dseg:CA70 00 00                                           dw 0
// WZD dseg:CA72 00 00                                           dw 0

// WZD dseg:CA72                                                 END: ovr140 - Uninitialized Data



// WZD dseg:CA74                                                 BEGIN:  ovr141 - Uninitialized Data

// WZD dseg:CA74
int16_t IDK_autosave;

// WZD dseg:CA74                                                 END:  ovr141 - Uninitialized Data



/*
    WIZARDS.EXE  ovr060
*/

// WZD o60p01
// ~ MoO2  Module: SHIPSTAK  Remove_Non_Detected_Ships_()  Delete_Ship_Stack_()  Delete_Ship_Node_()
/**
 * @brief Removes dead/dismissed units from the global unit table and compacts indices.
 *
 * @details
 * This routine scans @c _UNITS[] and deletes entries whose owner index is outside
 * the valid active-owner range (human through neutral). Such entries represent
 * units previously marked for removal (for example by @c Kill_Unit()).
 *
 * For each removed unit, the function compacts the unit array via
 * @c Delete_Structure(), decrements @c _units, and then fixes hero references:
 * every hero slot in every player whose @c unit_idx is greater than the deleted
 * position is decremented by one to stay aligned with shifted unit indices.
 *
 * Iteration uses a while-loop with in-place compaction semantics:
 * when a deletion occurs, the same index is re-checked (no increment) so the
 * unit shifted into that slot is processed correctly.
 *
 * @return This function returns no value.
 *
 * @note A unit is considered removable when
 *       @c owner_idx < HUMAN_PLAYER_IDX or @c owner_idx > NEUTRAL_PLAYER_IDX.
 * @note Hero references equal to @c ST_UNDEFINED are ignored during index-fixup.
 * @note The local @c unit_type variable is currently read but not used for
 *       decision-making; behavior is driven by owner index bounds.
 * @note This function mutates global structures: @c _UNITS[], @c _units,
 *       and @c _players[].Heroes[].unit_idx.
 *
 * @see Kill_Unit(), Delete_Structure(), Next_Turn_Proc(), Next_Turn_Calc()
 */
void Delete_Dead_Units(void)
{
    int16_t unit_type = 0;
    int16_t itr_heroes = 0;
    int16_t itr_units = 0;
    int16_t itr_players = 0;

    itr_units = 0;
    while(itr_units < _units)
    {
        unit_type = _UNITS[itr_units].type;
        if(
            (_UNITS[itr_units].owner_idx < 0)
            ||
            (_UNITS[itr_units].owner_idx > NEUTRAL_PLAYER_IDX)
        )
        {
            OldGameBridge::RemoveUnitSlot(itr_units);
            /* Decrement the unit index for any owned heroes whose unit index is greater than the deleted unit's index */
            for(itr_players = 0; itr_players < _num_players; itr_players++)
                for(itr_heroes = 0; itr_heroes < NUM_HEROES; itr_heroes++)
                    if((_players[itr_players].Heroes[itr_heroes].unit_idx != ST_UNDEFINED) && (_players[itr_players].Heroes[itr_heroes].unit_idx > itr_units))
                        _players[itr_players].Heroes[itr_heroes].unit_idx -= 1;
            continue;  /* Re-check the unit that shifted into this slot. */
        }
        itr_units++;
    }
}


// WZD o60p02
/*
    returns the maximum scout range of all _units[] at wx, wy, wp

XREF:
    j_IDK_City_Radius_s34255()
        Do_Plane_Shift()
        EarthGateTeleport()
        Cast_PlaneShift()
*/
int16_t Player_Units_Max_Range(int16_t player_idx, int16_t wx, int16_t wy, int16_t wp)
{
    int16_t range;
    int16_t itr_units;  // _DI_

    range = 1;

    for(itr_units = 0; itr_units < _units; itr_units++)
    {
        if(_UNITS[itr_units].owner_idx == player_idx)
        {
            if(
                (_UNITS[itr_units].wp == wp)
                ||
                (_UNITS[itr_units].in_tower == ST_TRUE)
            )
            {
                if(
                    (_UNITS[itr_units].wx == wx)
                    &&
                    (_UNITS[itr_units].wy == wy)
                )
                {
                    if(_UNITS[itr_units].Sight_Range > range)
                    {
                        range = _UNITS[itr_units].Sight_Range;
                    }
                }
            }
        }
    }

    return range;
}


// WZD o60p03
/*
GARBAGE
XREF:
    NX_j_o060p03_empty_function()
*/
static void o060p03_empty_function(void)
{
/*
push    bp
mov     bp, sp
pop     bp
retf
*/
}


// What towns have finished, or can no longer produce, and the town itself. Part of Next_Turn_Proc().
void Show_Town_Messages(void)
{
    char temp_string[LEN_TEMP_STRING] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    int16_t orig_map_plane = 0;
    int16_t itr_msg = 0;
    int16_t curr_prod_idx = 0;

    if(g_bldg_msg_ctr > 0)
    {

        LOG_DEBUG(LOG_CAT_GENERAL, "DEBUG: [%s, %d]: Next_Turn_Proc(): if(g_bldg_msg_ctr > 0)", __FILE__, __LINE__);

        o62p01_empty_function(_current_player_idx);

        for(itr_msg = 0; itr_msg < g_bldg_msg_ctr; itr_msg++)
        {
            if(MSG_Building_Complete[itr_msg].city_idx != ST_UNDEFINED)
            {

                LOG_DEBUG(LOG_CAT_GENERAL, "DEBUG: [%s, %d]: Next_Turn_Proc(): if(MSG_Building_Complete[itr_msg].city_idx != ST_UNDEFINED)", __FILE__, __LINE__);

                _city_idx = MSG_Building_Complete[itr_msg].city_idx;
                /* City_Delete_Building_Complete_Messages() can leave one index too high (OGBUG there): behind the last city, where the original showed its leftover copy */
                SETMAX(_city_idx, (_cities - 1));
                orig_map_plane = _map_plane;
                _map_plane = _CITIES[_city_idx].wp;
                if(MSG_Building_Complete[itr_msg].bldg_type_idx >= ToIndex(EBuilding::None))
                {

                    LOG_DEBUG(LOG_CAT_GENERAL, "DEBUG: [%s, %d]: Next_Turn_Proc(): if(MSG_Building_Complete[itr_msg].bldg_type_idx >= EBuilding::None)", __FILE__, __LINE__);

                    city_built_bldg_idx = MSG_Building_Complete[itr_msg].bldg_type_idx;
                    Center_Map(&_map_x, &_map_y, _CITIES[_city_idx].wx, _CITIES[_city_idx].wy, _map_plane);
                    City_Built_Building_Message(5, 101, _city_idx, city_built_bldg_idx);

                    /* the city goes on with its queue, no need to open it */
                    if(_city_queues[_city_idx].count > 1)
                    {
                        cityscreen_city_built_bldg_idx = ST_UNDEFINED;
                        _map_plane = orig_map_plane;
                        MSG_Building_Complete[itr_msg].city_idx = ST_UNDEFINED;
                        continue;
                    }
                }
                else  /* (MSG_Building_Complete[itr_msg].bldg_type_idx < EBuilding::None) */
                {
                    if(_CITIES[_city_idx].construction == ToIndex(EBuilding::Auto))
                    {
                        _CITIES[_city_idx].construction = ToIndex(EBuilding::Housing);
                    }
                    else
                    {

                        LOG_DEBUG(LOG_CAT_GENERAL, "DEBUG: [%s, %d]: Next_Turn_Proc(): (MSG_Building_Complete[itr_msg].bldg_type_idx < EBuilding::None)", __FILE__, __LINE__);

                        stu_strcpy(GUI_NearMsgString, "The ");
                        stu_strcat(GUI_NearMsgString, _city_size_names[_CITIES[_city_idx].size]);
                        stu_strcat(GUI_NearMsgString, " of ");
                        stu_strcpy(near_buffer, _CITIES[_city_idx].name);
                        stu_strcat(GUI_NearMsgString, near_buffer);
                        stu_strcat(GUI_NearMsgString, " can no longer produce ");
                        curr_prod_idx = _CITIES[_city_idx].construction;
                        if(curr_prod_idx >= 100)
                        {
                            curr_prod_idx -= 100;
                            stu_strcat(GUI_NearMsgString, *_unit_type_table[curr_prod_idx].name);
                        }
                        else
                        {
                            stu_strcpy(temp_string, bldg_data_table[curr_prod_idx].name);
                            stu_strcat(GUI_NearMsgString, An(&temp_string[0]));
                            stu_strcat(GUI_NearMsgString, " ");
                            stu_strcat(GUI_NearMsgString, temp_string);
                        }
                        stu_strcat(GUI_NearMsgString, ".");
                        Warn0(GUI_NearMsgString);
                        OldGameBridge::DropImpossibleProducts(_city_idx);
                    }
                }

                current_screen = scr_City_Screen;
                City_Screen();
                Set_Draw_Active_Stack_Always();
                _map_plane = orig_map_plane;
                MSG_Building_Complete[itr_msg].city_idx = -1;
            }
        }
    }
}


// WZD o60p04
void Next_Turn_Proc(void)
{
    int16_t DBG_itr_cities = 0;

    TRACE_ENTER();


    Delete_Dead_Units();
    /* CLAUDE: GD 600 -- _UNITS after Next_Turn_Proc's 1st Delete_Dead_Units (before
     * All_Units_In_Towers), matching OG's j_All_Units_In_Towers landmark #1.  This is the
     * FIRST Next-Turn capture (before Next_Turn_Calc), hence 600 < 601.  Fire once. */
    STU_GD_ONCE("600_Delete_Dead_Units_NextTurnProc_1_U", STU_GD_Dump_Units("600_Delete_Dead_Units_NextTurnProc_1_U"));  /* CLAUDE */
    All_Units_In_Towers();


    Set_Unit_Draw_Priority();
    Set_Entities_On_Map_Window(_map_x, _map_y, _map_plane);
    Reset_Map_Draw();


    Forget_Squares_Seen_Before();       // the others move now
    Remember_What_Is_In_Sight();
    Next_Turn_Calc();
    Remember_What_Is_In_Sight();
    Forget_Squares_Seen_Before();


    Cache_Graphics_Overland();


    Delete_Dead_Units();
    /* CLAUDE: GD 634 -- _UNITS after Next_Turn_Proc's 2nd Delete_Dead_Units (before
     * All_Units_In_Towers), matching OG's j_All_Units_In_Towers landmark #2.  Fire once. */
    STU_GD_ONCE("634_Delete_Dead_Units_NextTurnProc_2_U", STU_GD_Dump_Units("634_Delete_Dead_Units_NextTurnProc_2_U"));  /* CLAUDE */
    All_Units_In_Towers();



    if(_person_count > 1)
    {
        Update_Units_MvsSts();
        Expect_Reports();       // each person gets them at the start of the own turn
        current_screen = scr_Main_Screen;
        TRACE_EXIT();
        return;
    }

    // OG-MoM does not show/wait/do anything here if there are no message
    if(magic_set.end_of_turn_summary == ST_TRUE)
    {

        Chancellor_Screen(0);

    }



    Show_Town_Messages();


    /* EOG_HACK */  // current_screen = scr_Main_Screen;


    g_bldg_msg_ctr = 0;



    Update_Units_MvsSts();

    o62p01_empty_function(_current_player_idx);

    o59p10_empty_function();

#ifdef STU_DEBUG
    if(_person_count == 1)      // a cheat for debugging, unfair with several people
    {
        _players[HUMAN_PLAYER_IDX].casting_cost_remaining = 0;
    }
#endif

    if(
        (_players[_current_player_idx].casting_cost_remaining <= 0)
        &&
        (_players[_current_player_idx].casting_spell_idx > ToIndex(ESpell::None)))
    {

        Cast_Spell_Overland(_current_player_idx);

        /* EOG_HACK */  magic_master_idx = Get_Winner();

    }

    /* EOG_HACK */  if(magic_master_idx != ST_UNDEFINED) { current_screen = scr_Main_Menu_Screen; } else { current_screen = scr_Main_Screen; }

    all_units_moved = ST_FALSE;

    WIZ_NextIdleStack(_current_player_idx, &_map_x, &_map_y, &_map_plane);

    Reset_Draw_Active_Stack();


    TRACE_EXIT();

}


// WZD o60p05
// drake178: AI_ResetUnitMoves()
/*
marks all AI units that are on patrol, building a
road, or have the unknown status 6 as finished; marks
all AI units that are waiting or have reached their
destinations as ready; resets the movement allowance
of all AI units; and updates the visibility
*/
/*

sets Finished, moves2_max, moves2
handles Statis
calls All_AI_Players_Contacted(), which calls Update_Scouted_And_Contacted()

XREF
    j_All_AI_Refresh_Units_Movement()
        Loaded_Game_Update_WZD()
        Loaded_Game_Update()

*/
void All_AI_Refresh_Units_Movement(void)
{
    int16_t itr_units = 0;  // _SI_

    for(itr_units = 0; itr_units < _units; itr_units++)
    {

        if(_UNITS[itr_units].owner_idx != _current_player_idx)  // ¿ current player ?
        {

            _UNITS[itr_units].Finished = ST_FALSE;

            if(
                (_UNITS[itr_units].Status == us_Patrol)
                ||
                (_UNITS[itr_units].Status == us_BuildRoad)
                ||
                (_UNITS[itr_units].Status == us_Casting)
            )
            {

                _UNITS[itr_units].Finished = ST_TRUE;

            }

            if(
                (_UNITS[itr_units].Status == us_Wait)
                ||
                (_UNITS[itr_units].Status == us_ReachedDest)
                ||
                (_UNITS[itr_units].Status == us_Ready)
            )
            {

                _UNITS[itr_units].moves2_max = (int8_t)OldGameBridge::GetUnitMoves(itr_units);

                _UNITS[itr_units].moves2 = _UNITS[itr_units].moves2_max;

                if((_UNITS[itr_units].mutations & (C_STASISINIT | C_STASISLINGER)) != 0)
                {

                    _UNITS[itr_units].Finished = ST_TRUE;

                }

            }

        }

    }

    All_AI_Players_Contacted();

}


// WZD o60p06
// ¿ AI version ?
/*
updates Finished, Status, moves2_max, moves2
*/
void Update_Units_MvsSts(void)
{
    OldGameBridge::RefreshUnitMoves();
    All_AI_Players_Contacted();

}


// WZD o60p07
// drake178: TILE_VisibilityUpdt()
// ¿ MoO2  Module: CONTACTS  Compute_Contacts_() ?
/*
marks all AI wizards as having contacted the human
player (one-sided), processes Nature Awareness
contacting wizards whose units are visible, and calls
TILE_VisibilityReset to refresh the bit maps

Invisibility BUG: only checks the enchantment in the
Nature Awareness loop, ignoring both natural ability
and item power
*/
/*

Cast_Natures_Awareness()
    |-> Cheat_Reveal()
    |-> All_AI_Players_Contacted()

*/
void All_AI_Players_Contacted(void)
{
    int16_t itr_players = 0;
    int16_t itr_units = 0;

    for(itr_players = 0; itr_players < _num_players; itr_players++)
    {

        /* Mark self as contacted. (Why?)*/
        _players[itr_players].Dipl.Contacted[itr_players] = ST_TRUE;

        if(_players[itr_players].Globals[ToIndex(EOverlandEnchantment::NaturesAwareness)] != ST_FALSE)
        {

            for(itr_units = 0; itr_units < _units; itr_units++)
            {

                if(
                    (_UNITS[itr_units].owner_idx != ST_UNDEFINED)
                    &&
                    (_UNITS[itr_units].owner_idx != itr_players)
                    &&
                    (_UNITS[itr_units].owner_idx != NEUTRAL_PLAYER_IDX)
                    &&
                    ((_UNITS[itr_units].enchantments & UE_INVISIBILITY) == 0)  /* OGBUG: only checks enchantment, not ability or item */
                )
                {

                    _players[itr_players].Dipl.Contacted[_UNITS[itr_units].owner_idx] = ST_TRUE;

                    _players[_UNITS[itr_units].owner_idx].Dipl.Contacted[itr_players] = ST_TRUE;

                }

            }

        }

    }

    Update_Scouted_And_Contacted();
    // TST  Validate_Square_Scouted(18,11,0);

}



/*
    WIZARDS.EXE  ovr119
*/

// WZD o119p01
void Next_Turn_Calc(void)
{
    int16_t itr_players = 0;
    int16_t DBG_itr_cities = 0;
    int16_t itr_cities = 0;  /* CLAUDE */  // _SI_
    int16_t auto_build_flag = 0;  /* CLAUDE */  // _DI_
#ifdef STU_DEBUG
    uint64_t ntc_start_ms = Platform_Get_Millies();
#endif

    TRACE_ENTER();

/* CLAUDE: the hand-toggled two-#define PHASE macro that used to sit here has been replaced by the
 * build-gated PERF_CALL zone (platform/include/Platform_Perf.h, PRD-Performance-Management FR6/FR7).
 * The stage breakdown below is unchanged -- PERF_CALL stringizes the same call text as the zone
 * name.  What changed: the switch is now the PERF_INSTRUMENT build option instead of commenting out
 * one of two #defines by hand, and the zone body no longer calls LOG_INFO inside the timed region
 * (which used to inflate the very stage times it reported). */

    Set_Random_Seed(RNG_AI_Turn_Seed);

    Set_Mouse_List(1, mouse_list_hourglass);

    // All_City_Calculations();
/* CLAUDE */ PERF_CALL(All_City_Calculations());

    // AI_Kill_Lame_Units();  // ¿ BUGBUG  leaves dead/deleteable units lying around ?
/* CLAUDE */ PERF_CALL(AI_Kill_Lame_Units());

    // AI_Next_Turn();
/* CLAUDE */ PERF_CALL(AI_Next_Turn());
    /* CLAUDE: GD point 618 -- _UNITS AFTER AI_Next_Turn (captured at the call site,
     * BEFORE the following Next_Turn_Process_Purify(), mirroring OG's far-return into
     * Next_Turn_Calc).  Tells whether the divergent neutral units (_UNITS[48..50], owner
     * 5 / type 104 in OG, absent in ReMoM) exist by the end of the AI turn or are created
     * in a later Next_Turn_Calc phase.  Fire once. */
    STU_GD_ONCE("618_AI_Next_Turn_Return_U", STU_GD_Dump_Units("618_AI_Next_Turn_Return_U"));  /* CLAUDE */

    // Next_Turn_Process_Purify();
/* CLAUDE */ PERF_CALL(Next_Turn_Process_Purify());

    // Initialize_Reports();
/* CLAUDE */ for(int16_t person = 0; person < _person_count; person++) { const FSeatGuard Seat(person); PERF_CALL(Initialize_Reports()); }

    /* CLAUDE */  /* REBUG */  // branch order 1:1 with ovr119/Next_Turn_Calc.asm 29-31 ('cmp g_timestop_player_num, 0 / jz loc_9EC56 / jmp loc_9ED9A'): the normal turn is the then-block, the Time Stop turn (asm 147-178) the else-block
//    /* OGBUG  tests g_timestop_player_num, not the caster's Globals[EOverlandEnchantment::TimeStop]: an AI whose mana_reserve was 0 had all its globals, Time Stop included, cleared by AI_Sanity_Check_Overland_Enchantments() inside AI_Next_Turn() above, yet this turn still runs as a Time Stop turn */
//    if(g_timestop_player_num != 0)
//    {
//
//        _players[PLAYER_IDX(g_timestop_player_num)].mana_reserve -= 200;  // manual says 150
//
//        if(_players[PLAYER_IDX(g_timestop_player_num)].mana_reserve < 0)
//        {
//
//            _players[PLAYER_IDX(g_timestop_player_num)].mana_reserve = 0;
//
//            _players[PLAYER_IDX(g_timestop_player_num)].Globals[EOverlandEnchantment::TimeStop] = 0;
//
//            if(PLAYER_IDX(g_timestop_player_num) == HUMAN_PLAYER_IDX)
//            {
//
//                MSG_GEs_Lost = 1;
//
//            }
//
//            g_timestop_player_num = 0;
//
//        }
//
//    }
//    else
//    {
    /* OGBUG  tests g_timestop_player_num, not the caster's Globals[EOverlandEnchantment::TimeStop]: an AI whose mana_reserve was 0 had all its globals, Time Stop included, cleared by AI_Sanity_Check_Overland_Enchantments() inside AI_Next_Turn() above, yet this turn still runs as a Time Stop turn */
    if(g_timestop_player_num == 0)
    {

        // Decrease_Peace_Duration();
/* CLAUDE */ PERF_CALL(Decrease_Peace_Duration());

        // Update_Players_Gold_Reserve();
/* CLAUDE */ LOG_INFO(LOG_CAT_NEXTTURN, "[GOLD] BEFORE Update_Players_Gold_Reserve: gold_reserve=%d", (int)_players[0].gold_reserve);
/* CLAUDE */ PERF_CALL(OldGameBridge::ApplyGoldIncome());
/* CLAUDE */ LOG_INFO(LOG_CAT_NEXTTURN, "[GOLD] AFTER  Update_Players_Gold_Reserve: gold_reserve=%d", (int)_players[0].gold_reserve);

        // Players_Update_Magic_Power();
/* CLAUDE */ PERF_CALL(OldGameBridge::UpdateMagicPower());

        // Players_Apply_Magic_Power();
/* CLAUDE */ PERF_CALL(OldGameBridge::ApplyMagicIncome());

        // Players_Check_Spell_Research();
/* CLAUDE */ PERF_CALL(Players_Check_Spell_Research());

        // Main_Screen_Disable_Income_Warning();
/* CLAUDE */ PERF_CALL(Main_Screen_Disable_Income_Warning());

        if(
            (DBG_Alt_A_State == ST_FALSE)
            &&
            (magic_set.random_events == ST_TRUE)
        )
        {

            // Determine_Event();
/* CLAUDE */ PERF_CALL(Determine_Event());

        }

        // Event_Twiddle();
        /* CLAUDE */ PERF_CALL(Event_Twiddle());
        /* EOG_HACK */  if(magic_master_idx != ST_UNDEFINED) { return; }  /* OG-MoM: rebellion Respawned here; skip the post-endgame tail */

/* CLAUDE */ LOG_INFO(LOG_CAT_NEXTTURN, "[GOLD] BEFORE Players_Apply_Upkeeps: gold_reserve=%d", (int)_players[0].gold_reserve);
        // Players_Apply_Upkeeps();
/* CLAUDE */ PERF_CALL(Players_Apply_Upkeeps());
/* CLAUDE */ LOG_INFO(LOG_CAT_NEXTTURN, "[GOLD] AFTER  Players_Apply_Upkeeps: gold_reserve=%d", (int)_players[0].gold_reserve);

        EMMDATAH_Map();

        // All_Outpost_Population_Growth();
/* CLAUDE */ PERF_CALL(All_Outpost_Population_Growth());
    /* CLAUDE: GD point 621 -- _UNITS after All_Outpost_Population_Growth, before the
     * following Apply_City_Changes(), mirroring OG (which fires at the j_Apply_City_Changes
     * landmark to dodge the ovr119 overlay eviction on return).  Fire once. */
    STU_GD_ONCE("621_All_Outpost_Population_Growth_Return_U", STU_GD_Dump_Units("621_All_Outpost_Population_Growth_Return_U"));  /* CLAUDE */

        // Apply_City_Changes();
/* CLAUDE */ PERF_CALL(Apply_City_Changes());

        // Diplomacy_Growth_For_Enchantments();
/* CLAUDE */ PERF_CALL(Diplomacy_Growth_For_Enchantments());


        /*
            BEGIN: Grand Vizier
        */
        if(grand_vizier == ST_TRUE)
        {
            // TODO
            /* CLAUDE */  /* asm: ovr119/Next_Turn_Calc.asm @@Loop_Cities_Enter .. loc_9ED2A - was not reconstructed */
            for(itr_cities = 0; itr_cities < _cities; itr_cities++)
            {
                if(_CITIES[itr_cities].owner_idx == HUMAN_PLAYER_IDX)
                {
                    auto_build_flag = ST_FALSE;
                    if(_CITIES[itr_cities].construction == ToIndex(EBuilding::Auto))
                    {
                        auto_build_flag = ST_TRUE;
                    }
                    if(
                        (_CITIES[itr_cities].construction == ToIndex(EBuilding::Housing))
                        ||
                        (_CITIES[itr_cities].construction == ToIndex(EBuilding::TradeGoods))
                    )
                    {
                        if(Random(4) == 1)
                        {
                            auto_build_flag = ST_TRUE;
                        }
                    }
                    if(auto_build_flag == ST_TRUE)
                    {
                        Player_Colony_Autobuild_HP(itr_cities);
                    }
                }
            }
        }
        /*
            END: Grand Vizier
        */


        // Determine_Offer();
/* CLAUDE */ PERF_CALL(Determine_Offer());
    /* CLAUDE: GD point 627 -- _UNITS after Determine_Offer (before the following
     * Set_Mouse_List), mirroring OG's far-return into Next_Turn_Calc+0x11F.  Fire once. */
    STU_GD_ONCE("627_Determine_Offer_Return_U", STU_GD_Dump_Units("627_Determine_Offer_Return_U"));  /* CLAUDE */


        Set_Mouse_List(1, mouse_list_hourglass);


        // All_City_Nightshade_Count();
/* CLAUDE */ PERF_CALL(All_City_Nightshade_Count());


        /*
            BEGIN:  NPC Diplomacy
        */

        // Diplomacy_Growth();
/* CLAUDE */ PERF_CALL(Diplomacy_Growth());

        // Determine_First_Contacts();
/* CLAUDE */ for(int16_t person = 0; person < _person_count; person++) { const FSeatGuard Seat(person); PERF_CALL(Determine_First_Contacts()); }

        Set_Mouse_List(1, mouse_list_hourglass);

        PERF_CALL(NPC_To_NPC_Treaty_Negotiations());

        /* OGBUG  sets the hourglass cursor right before NPC_To_Human_Diplomacy(), whose conversations with the human are interactive: the mouse shows the hourglass while an AI wizard talks to you */
        Set_Mouse_List(1, mouse_list_hourglass);

        // NPC_To_Human_Diplomacy();
/* CLAUDE */ if(_person_count == 1) { PERF_CALL(NPC_To_Human_Diplomacy()); }

        // Resolve_Delayed_Diplomacy_Orders();
/* CLAUDE */ PERF_CALL(Resolve_Delayed_Diplomacy_Orders());

        Set_Mouse_List(1, mouse_list_hourglass);

        // End_Of_Turn_Diplomacy_Adjustments();
/* CLAUDE */ PERF_CALL(End_Of_Turn_Diplomacy_Adjustments());

        // Modifier_Diplomacy_Adjustments();
/* CLAUDE */ PERF_CALL(Modifier_Diplomacy_Adjustments());

        /*
            END:  NPC Diplomacy
        */


        // Cool_Off_Volcanoes();
/* CLAUDE */ PERF_CALL(Cool_Off_Volcanoes());

    }
    else
    {

        _players[PLAYER_IDX(g_timestop_player_num)].mana_reserve -= 200;  // manual says 150

        /* CLAUDE */  // if(_players[PLAYER_IDX(g_timestop_player_num)].mana_reserve < 0)
        /* CLAUDE */  /* REBUG */  // mana_reserve is uint16_t in ReMoM, so '< 0' was never true; the asm (165 'cmp [word ptr bx], 0 / jge') is a signed compare
        if(_players[PLAYER_IDX(g_timestop_player_num)].mana_reserve < 0)
        {

            _players[PLAYER_IDX(g_timestop_player_num)].mana_reserve = 0;

            _players[PLAYER_IDX(g_timestop_player_num)].Globals[ToIndex(EOverlandEnchantment::TimeStop)] = 0;

            if(PLAYER_IDX(g_timestop_player_num) == HUMAN_PLAYER_IDX)
            {

                MSG_GEs_Lost = 1;

            }

            g_timestop_player_num = 0;

        }

    }


    // All_Players_Apply_Spell_Casting();
/* CLAUDE */ PERF_CALL(All_Players_Apply_Spell_Casting());


    // Delete_Dead_Units();  // ¿ here, because we may have killed units with a spell, just above ?
/* CLAUDE */ PERF_CALL(Delete_Dead_Units());  /* j_Delete_Dead_Units() */
    /* CLAUDE: GD 630 -- _UNITS after Next_Turn_Calc's Delete_Dead_Units (before
     * Set_Unit_Draw_Priority), matching OG's far-return into Next_Turn_Calc+0x1ED.  Fire once. */
    STU_GD_ONCE("630_Delete_Dead_Units_NextTurnCalc_U", STU_GD_Dump_Units("630_Delete_Dead_Units_NextTurnCalc_U"));  /* CLAUDE */


    // Set_Unit_Draw_Priority();
/* CLAUDE */ PERF_CALL(Set_Unit_Draw_Priority());

    // Set_Entities_On_Map_Window(_map_x, _map_y, _map_plane);
/* CLAUDE */ PERF_CALL(Set_Entities_On_Map_Window(_map_x, _map_y, _map_plane));


    PERF_CALL(OldGameBridge::ForgetRemovedBuildings());


/* CLAUDE */ PERF_CALL(OldGameBridge::TrainUnits());
    /* CLAUDE: GD point 631 -- _UNITS after Do_All_Units_XP_Check (before the following
     * Heal_All_Units), mirroring OG's far-return into Next_Turn_Calc+0x210.  Fire once. */
    STU_GD_ONCE("631_Do_All_Units_XP_Check_Return_U", STU_GD_Dump_Units("631_Do_All_Units_XP_Check_Return_U"));  /* CLAUDE */


/* CLAUDE */ PERF_CALL(OldGameBridge::HealUnits());
    /* CLAUDE: GD point 632 -- _UNITS after Heal_All_Units, before the following
     * Record_History(), mirroring OG's far-return into Next_Turn_Calc.  Fire once. */
    STU_GD_ONCE("632_Heal_All_Units_Return_U", STU_GD_Dump_Units("632_Heal_All_Units_Return_U"));  /* CLAUDE */


    /* OGBUG  Record_History() runs after the Time Stop branch, so it runs on every turn: during a Time Stop it still recomputes the Astrologer values and writes a new Historian entry for every wizard (at the _turn that also keeps advancing below) */
    // Record_History();
/* CLAUDE */ PERF_CALL(Record_History());



    // Increment_Background_Music();
/* CLAUDE */ PERF_CALL(Increment_Background_Music());


    /* OGBUG  the turn counter advances every turn, also during Time Stop (whose branch above only skips the other players' processing and charges the caster 200 mana): the date and everything that reads _turn (e.g. Do_Autosave's every-4th-turn test) move on during the frozen turns */
    _turn++;


    OldGameBridge::LimitReserves();



    // Main_Screen_Enable_Income_Warning();
/* CLAUDE */ PERF_CALL(Main_Screen_Enable_Income_Warning());


    /* OGBUG  the autosave (every 4th turn, SAVE9.GAM) is written in the middle of the turn change: after _turn++ but before the All_City_Calculations() below, the new RNG_AI_Turn_Seed, and everything Next_Turn_Proc does after this returns (Update_Units_MvsSts resets moves); */
    /* OGBUG  Loaded_Game_Update re-runs All_AI_Refresh_Units_Movement (not Update_Units_MvsSts), which skips the human's units, so after loading SAVE9 the human's units start the turn with the moves they had left at the end of the previous turn */
    // Do_Autosave();
/* CLAUDE */ PERF_CALL(Do_Autosave());


    // All_City_Calculations();
/* CLAUDE */ PERF_CALL(All_City_Calculations());
    /* CLAUDE: GD point 633 -- _UNITS after the LATE (end-of-turn) All_City_Calculations,
     * before the following Get_Random_Seed(), mirroring the OG capture point (OG fires at
     * Get_Random_Seed to dodge the ovr119 overlay eviction on return).  Fire once. */
    STU_GD_ONCE("633_All_City_Calculations_Return_U", STU_GD_Dump_Units("633_All_City_Calculations_Return_U"));  /* CLAUDE */


    RNG_AI_Turn_Seed = Get_Random_Seed();


    Set_Mouse_List(1, mouse_list_default);


#ifdef STU_DEBUG
    {
        uint64_t ntc_end_ms = Platform_Get_Millies();
        uint64_t ntc_dur_ms = ntc_end_ms - ntc_start_ms;
        LOG_INFO(LOG_CAT_NEXTTURN, "[GOLD] END Next_Turn_Calc: gold_reserve=%d", (int)_players[0].gold_reserve);
/* CLAUDE */ #undef PHASE
    }
#endif

    TRACE_EXIT();

}


// WZD o119p02
// MoO2  Module:  Do_Colony_Calculations_() &&|| All_Colony_Calculations_()

/*
    For All Cities
    OldGameBridge::UpdateTown() ...sets _CITIES[].food2_units, Production, Gold, Upkeep, Research, Power
    make sane farmer and rebel count
*/
void All_Colony_Calculations(void)
{
    int16_t minimum_farmer_count = 0;
    int16_t itr_cities = 0;
    for(itr_cities = 0; itr_cities < _cities; itr_cities++)
    {
        OldGameBridge::UpdateTown(itr_cities);
        minimum_farmer_count = OldGameBridge::CountMinimumFarmers(itr_cities);
        if(_CITIES[itr_cities].farmer_count < minimum_farmer_count)
        {
            _CITIES[itr_cities].farmer_count = (int8_t)minimum_farmer_count;
        }
        OldGameBridge::CountRebels(itr_cities);
    }
}


// WZD o119p03
// sub_9EF06                                      ovr119




/*
    WIZARDS.EXE  ovr121
*/

// WZD o121p03
// drake178: WIZ_GetCastingCost()
int16_t Casting_Cost(int16_t player_idx, int16_t spell_idx, int16_t combat_flag)
{
    int16_t cast_cost_reduction;
    int16_t Evil_Omens_Up;
    int16_t itr_players;
    int16_t casting_cost;  // _SI_

    cast_cost_reduction = OldGameBridge::GetCastingCostReduction(player_idx, spell_idx);

    casting_cost = spell_data_table[spell_idx].casting_cost;

    if(
        (spell_data_table[spell_idx].magic_realm == sbr_Nature) ||
        (spell_data_table[spell_idx].magic_realm == sbr_Life)
    )
    {
        Evil_Omens_Up = ST_FALSE;

        /* OGBUG  scans every player, the caster included: any wizard's Evil Omens (even the caster's own) makes this caster's Nature / Life spells cost x 3 / 2 */
        for(itr_players = 0; itr_players < _num_players; itr_players++)
        {
            if(_players[itr_players].Globals[ToIndex(EOverlandEnchantment::EvilOmens)] > 0)
            {
                Evil_Omens_Up = ST_TRUE;
            }
        }

        if(Evil_Omens_Up == ST_TRUE)
        {
            casting_cost = ((casting_cost * 3) / 2);
        }

    }

    // DEDUCE(JimBalcomb,20240112):  What's this about? I don't see where this 5x is covered in the manual.
    if(
        (
            (spell_data_table[spell_idx].Eligibility == 0)
            ||
            (spell_data_table[spell_idx].Eligibility == 2)
            ||
            (spell_data_table[spell_idx].Eligibility == 3)
        ) &&
        combat_flag == ST_FALSE
    )
    {
        casting_cost = (casting_cost * 5);
    }

    /* OGBUG  cast_cost_reduction from Casting_Cost_Reduction() is never capped (books over 7 x 10 + Masteries + Artificer + Conjurer + Runemaster): at 100 the spell costs 0, above 100 the cost goes negative */
    // casting_cost = (casting_cost - ((casting_cost * cast_cost_reduction) / 100));
    /* CLAUDE */  /* REBUG */  casting_cost = (casting_cost - (((int32_t)casting_cost * (int32_t)cast_cost_reduction) / 100));  /* asm: LXMUL@ / LDIV@ */

    return casting_cost;
}


// WZD o121p05
// drake178: WIZ_GetHeroCount()
int16_t Player_Hero_Count(int16_t player_idx)
{
    int16_t itr_hero_slots;  // _CX_
    int16_t hero_count;  // _SI_

    hero_count = 0;

    for(itr_hero_slots = 0; itr_hero_slots < NUM_HERO_SLOTS; itr_hero_slots++)
    {
        if(_players[player_idx].Heroes[itr_hero_slots].unit_idx != ST_UNDEFINED)
        {
            hero_count++;
        }
    }

    return hero_count;
}


// WZD o121p09
// drake178: UNIT_IsNormalUnit()
/*
; returns 1 for normal units, 0 for fantastic ones
; INCONSISTENT: treats Chaos Channeled units and Torin
; the Chosen as normal units
*/
/*
    returns ST_FALSE for summoned or undead

REMINDME:  ¿ Normal, Regular, Fantastic, Summoned, ... ?
*/
int16_t Unit_Is_Normal(int16_t unit_idx)
{
    int16_t unit_is_normal = 0;  // _DI_

    unit_is_normal = ST_TRUE;  /* CLAUDE */  /* REBUG */  /* asm: mov di, e_ST_TRUE - was missing, so ReMoM returned ST_FALSE for every unit */

    /* OGBUG  rejects only fantastic types and Undead (UM_UNDEAD), not the Chaos Channel mutations (CC_ARMOR / CC_FLIGHT / CC_BREATH): an already Chaos Channeled unit counts as normal, so Chaos Channels, Black Channels and the normal-units-only enchantments can target it again */
    if(
        ((_unit_type_table[_UNITS[unit_idx].type].Abilities & UA_FANTASTIC) != 0)
        ||
        ((_UNITS[unit_idx].mutations & UM_UNDEAD) != 0)
    )
    {

        unit_is_normal = ST_FALSE;

    }

    return unit_is_normal;

}


// WZD o121p10
// ¿ MoO2  ..._ALL_TECH_CHEAT..._MORE_MONEY_CHEAT... ?
void Cheat_Power(void)
{
    int16_t itr3;
    int16_t itr1;  // _SI_
    int16_t itr2;  // _DI_

    for(itr1 = 0; itr1 < NUM_RESEARCH_SPELLS; itr1++)
    {
        _players[HUMAN_PLAYER_IDX].research_spells[itr1] = 0;
    }

    for(itr1 = 0; itr1 < _num_players; itr1++)
    {
        _players[itr1].mana_reserve = 10000;
        _players[itr1].gold_reserve = 10000;
        _players[itr1].spell_casting_skill = 10000;
        _players[itr1].Nominal_Skill = OldGameBridge::GetCastingSkill(itr1);
        _players[itr1].Skill_Left = _players[itr1].Nominal_Skill;
        for(itr2 = 0; itr2 <= 5; itr2++)
        {
            for(itr3 = 0; itr3 < NUM_SPELLS_PER_MAGIC_REALM; itr3++)
            {
                if(_players[itr1].spells_list[((itr2 * NUM_SPELLS_PER_MAGIC_REALM) + itr3)] == sls_Knowable)
                {
                    _players[itr1].spells_list[((itr2 * NUM_SPELLS_PER_MAGIC_REALM) + itr3)] = sls_Known;
                }
            }
        }
    }

    _players[HUMAN_PLAYER_IDX].Globals[ToIndex(EOverlandEnchantment::DetectMagic)] = ST_TRUE;

    _players[HUMAN_PLAYER_IDX].researching_spell_idx = ToIndex(ESpell::None);

}


// WZD o121p11
// drake178: AI_GetThreat_UType()
/*
; calculates and returns an arbitrary unit threat value
; based on attack attributes, defense, and remaining
; hit points and figures; doubling ranged threat if any
; compared to the BU version of the same function
*/
/*

~== Effective_Unit_Strength()
~== Effective_Battle_Unit_Strength()

*/
int16_t Effective_Unit_Type_Strength(int16_t unit_type)
{
    int16_t temp = 0;
    int16_t unit_type_strength = 0;  // _DI_

    unit_type_strength = 0;

    temp = _unit_type_table[unit_type].Hits * _unit_type_table[unit_type].Figures;

    unit_type_strength += Get_Effective_Hits(temp, _unit_type_table[unit_type].Defense);

    if((_unit_type_table[unit_type].Ranged_Type / 10) <= rag_Magic)
    {

        unit_type_strength += (Get_Effective_Ranged_Strength(_unit_type_table[unit_type].Ranged, _unit_type_table[unit_type].Figures, _unit_type_table[unit_type].attack_attributes) * 2);

    }

    if(_unit_type_table[unit_type].Ranged_Type >= srat_Thrown)
    {

        temp = _unit_type_table[unit_type].Ranged;

        unit_type_strength += Get_Effective_Melee_Strength(_unit_type_table[unit_type].Melee, temp, _unit_type_table[unit_type].Figures, _unit_type_table[unit_type].attack_attributes, _unit_type_table[unit_type].Ranged_Type);

    }
    else
    {
        temp = 0;

        unit_type_strength += Get_Effective_Melee_Strength(_unit_type_table[unit_type].Melee, temp, _unit_type_table[unit_type].Figures, _unit_type_table[unit_type].attack_attributes, ST_UNDEFINED);

    }

    return unit_type_strength;

}


// WZD o121p12
// drake178: AI_GetThreat_UNIT()
/*
; calculates and returns an arbitrary unit threat value
; based on attack attributes, defense, and remaining
; hit points and figures; doubling ranged threat if any
; compared to the BU version of the same function
*/
/*

~== Effective_Unit_Type_Strength()
~== Effective_Battle_Unit_Strength()

*/
int16_t Effective_Unit_Strength(int16_t unit_idx)
{
    int16_t effective_strength = 0;
    int16_t temp = 0;
    if(
        (unit_idx < 0)
        ||
        (unit_idx > _units)
    )
    {
        return 0;
    }
    effective_strength = 0;
    Load_Battle_Unit(unit_idx, global_battle_unit);
    temp = ((global_battle_unit->figure_cnt * global_battle_unit->hits) - global_battle_unit->front_figure_damage);
    effective_strength += Get_Effective_Hits(temp, global_battle_unit->defense);
    if(
        ((global_battle_unit->ranged_type / 10) <= rag_Magic)
        &&
        (global_battle_unit->ranged_type != rat_UNDEF)
    )
    {
        effective_strength += (Get_Effective_Ranged_Strength(global_battle_unit->ranged, global_battle_unit->figure_cnt, (global_battle_unit->attack_attributes | global_battle_unit->ranged_attack_attributes)) * 2);
    }
    if(global_battle_unit->ranged_type >= srat_Thrown)
    {
        temp = global_battle_unit->ranged;
        effective_strength += Get_Effective_Melee_Strength(global_battle_unit->melee, temp, global_battle_unit->figure_cnt, (global_battle_unit->attack_attributes | global_battle_unit->melee_attack_attributes), global_battle_unit->ranged_type);
    }
    else
    {
        temp = 0;
        effective_strength += Get_Effective_Melee_Strength(global_battle_unit->melee, temp, global_battle_unit->figure_cnt, (global_battle_unit->attack_attributes | global_battle_unit->melee_attack_attributes), ST_UNDEFINED);
    }
    return effective_strength;
}


// WZD o121p13
// drake178: RP_GAME_UnitTypesUpdate()
/*
    sets Gold Upkeep Cost for 'Standard Units' (< 'Summoned Units' / 'Fantastic Creatures')
    sets Sound for all Unit Types
*/
void Patch_Units_Upkeep_And_Sound(void)
{
    int16_t itr_unit_types;  // _SI_

    LOG_DEBUG(LOG_CAT_GENERAL, "DEBUG: [%s, %d]: BEGIN: Patch_Units_Upkeep_And_Sound()", __FILE__, __LINE__);

/*
ovr121:1347
27 00 2E 00 39 00 42 00 4C 00 53 00 59 00 5F 00 68 00 72 00 78 00 7F 00 89 00 93 00
Zero_Gold_Units
_BarbSpearmen,
_BeastSpearmen,
_DrowSpearmen,
_DracSpearmen
_DwarfSwordsmen,
_GnollSpearmen,
_HflngSpearmen,
_HElfSpearmen
_HMenSpearmen,
_KlckSpearmen,
_LizSpearmen,
_NmdSpearmen
_OrcSpearmen,
_TrlSpearmen
*/
    for(itr_unit_types = 0; itr_unit_types < 154; itr_unit_types++)
    {
        switch(itr_unit_types)
        {
            case 0x27: /* _BarbSpearmen    */ 
            case 0x2E: /* _BeastSpearmen   */ 
            case 0x39: /* _DrowSpearmen    */ 
            case 0x42: /* _DracSpearme     */ 
            case 0x4C: /* _DwarfSwordsmen  */ 
            case 0x53: /* _GnollSpearmen   */ 
            case 0x59: /* _HflngSpearmen   */ 
            case 0x5F: /* _HElfSpearme     */ 
            case 0x68: /* _HMenSpearmen    */ 
            case 0x72: /* _KlckSpearmen    */ 
            case 0x78: /* _LizSpearmen     */ 
            case 0x7F: /* _NmdSpearme      */ 
            case 0x89: /* _OrcSpearmen     */ 
            case 0x93: /* _TrlSpearmen     */
            {
                _unit_type_table[itr_unit_types].Upkeep = 0;
            } break;
            default:
            {
                _unit_type_table[itr_unit_types].Upkeep = ((_unit_type_table[itr_unit_types].cost + 49) / 50);  // Dasm is doing a ceil(), somehow?
            }
        }
    }

    _unit_type_table[ToIndex(EUnitType::HeroDwarf)].Sound = 102;
    _unit_type_table[(0x24 / sizeof(struct s_UNIT_TYPE))].Sound = 102;
    _unit_type_table[(0x48 / sizeof(struct s_UNIT_TYPE))].Sound = 103;
    _unit_type_table[(0x6C / sizeof(struct s_UNIT_TYPE))].Sound = 102;
    _unit_type_table[(0x90 / sizeof(struct s_UNIT_TYPE))].Sound = 102;
    _unit_type_table[(0x0B4 / sizeof(struct s_UNIT_TYPE))].Sound = 102;
    _unit_type_table[(0x0D8 / sizeof(struct s_UNIT_TYPE))].Sound = 102;
    _unit_type_table[(0x0FC / sizeof(struct s_UNIT_TYPE))].Sound = 102;
    _unit_type_table[(0x120 / sizeof(struct s_UNIT_TYPE))].Sound = 102;
    _unit_type_table[(0x144 / sizeof(struct s_UNIT_TYPE))].Sound = 102;
    _unit_type_table[(0x168 / sizeof(struct s_UNIT_TYPE))].Sound = 103;
    _unit_type_table[(0x18C / sizeof(struct s_UNIT_TYPE))].Sound = 102;
    _unit_type_table[(0x1B0 / sizeof(struct s_UNIT_TYPE))].Sound = 102;
    _unit_type_table[(0x1D4 / sizeof(struct s_UNIT_TYPE))].Sound = 103;
    _unit_type_table[(0x1F8 / sizeof(struct s_UNIT_TYPE))].Sound = 102;
    _unit_type_table[(0x21C / sizeof(struct s_UNIT_TYPE))].Sound = 103;
    _unit_type_table[(0x240 / sizeof(struct s_UNIT_TYPE))].Sound = 102;
    _unit_type_table[(0x264 / sizeof(struct s_UNIT_TYPE))].Sound = 134;
    _unit_type_table[(0x288 / sizeof(struct s_UNIT_TYPE))].Sound = 103;
    _unit_type_table[(0x2AC / sizeof(struct s_UNIT_TYPE))].Sound = 102;
    _unit_type_table[(0x2D0 / sizeof(struct s_UNIT_TYPE))].Sound = 102;
    _unit_type_table[(0x2F4 / sizeof(struct s_UNIT_TYPE))].Sound = 102;
    _unit_type_table[(0x318 / sizeof(struct s_UNIT_TYPE))].Sound = 102;
    _unit_type_table[(0x33C / sizeof(struct s_UNIT_TYPE))].Sound = 103;
    _unit_type_table[(0x360 / sizeof(struct s_UNIT_TYPE))].Sound = 102;
    _unit_type_table[(0x384 / sizeof(struct s_UNIT_TYPE))].Sound = 103;
    _unit_type_table[(0x3A8 / sizeof(struct s_UNIT_TYPE))].Sound = 102;
    _unit_type_table[(0x3CC / sizeof(struct s_UNIT_TYPE))].Sound = 103;
    _unit_type_table[(0x3F0 / sizeof(struct s_UNIT_TYPE))].Sound = 102;
    _unit_type_table[(0x414 / sizeof(struct s_UNIT_TYPE))].Sound = 102;
    _unit_type_table[(0x438 / sizeof(struct s_UNIT_TYPE))].Sound = 102;
    _unit_type_table[(0x45C / sizeof(struct s_UNIT_TYPE))].Sound = 102;
    _unit_type_table[(0x480 / sizeof(struct s_UNIT_TYPE))].Sound = 103;
    _unit_type_table[(0x4A4 / sizeof(struct s_UNIT_TYPE))].Sound = 102;
    _unit_type_table[(0x4C8 / sizeof(struct s_UNIT_TYPE))].Sound = 102;
    _unit_type_table[(0x4EC / sizeof(struct s_UNIT_TYPE))].Sound = 134;
    _unit_type_table[(0x510 / sizeof(struct s_UNIT_TYPE))].Sound = 134;
    _unit_type_table[(0x534 / sizeof(struct s_UNIT_TYPE))].Sound = 134;
    _unit_type_table[(0x558 / sizeof(struct s_UNIT_TYPE))].Sound = 134;
    _unit_type_table[(0x57C / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x5A0 / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x5C4 / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x5E8 / sizeof(struct s_UNIT_TYPE))].Sound = 102;
    _unit_type_table[(0x60C / sizeof(struct s_UNIT_TYPE))].Sound = 151;
    _unit_type_table[(0x630 / sizeof(struct s_UNIT_TYPE))].Sound = 150;
    _unit_type_table[(0x654 / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x678 / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x69C / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x6C0 / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x6E4 / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x708 / sizeof(struct s_UNIT_TYPE))].Sound = 151;
    _unit_type_table[(0x72C / sizeof(struct s_UNIT_TYPE))].Sound = 151;
    _unit_type_table[(0x750 / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x774 / sizeof(struct s_UNIT_TYPE))].Sound = 150;
    _unit_type_table[(0x798 / sizeof(struct s_UNIT_TYPE))].Sound = 102;
    _unit_type_table[(0x7BC / sizeof(struct s_UNIT_TYPE))].Sound = 131;
    _unit_type_table[(0x7E0 / sizeof(struct s_UNIT_TYPE))].Sound = 85;
    _unit_type_table[(0x804 / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x828 / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x84C / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x870 / sizeof(struct s_UNIT_TYPE))].Sound = 102;
    _unit_type_table[(0x894 / sizeof(struct s_UNIT_TYPE))].Sound = 151;
    _unit_type_table[(0x8B8 / sizeof(struct s_UNIT_TYPE))].Sound = 150;
    _unit_type_table[(0x8DC / sizeof(struct s_UNIT_TYPE))].Sound = 6;
    _unit_type_table[(0x900 / sizeof(struct s_UNIT_TYPE))].Sound = 151;
    _unit_type_table[(0x924 / sizeof(struct s_UNIT_TYPE))].Sound = 134;
    _unit_type_table[(0x948 / sizeof(struct s_UNIT_TYPE))].Sound = 134;
    _unit_type_table[(0x96C / sizeof(struct s_UNIT_TYPE))].Sound = 134;
    _unit_type_table[(0x990 / sizeof(struct s_UNIT_TYPE))].Sound = 134;
    _unit_type_table[(0x9B4 / sizeof(struct s_UNIT_TYPE))].Sound = 134;
    _unit_type_table[(0x9D8 / sizeof(struct s_UNIT_TYPE))].Sound = 135;
    _unit_type_table[(0x9FC / sizeof(struct s_UNIT_TYPE))].Sound = 135;
    _unit_type_table[(0x0A20 / sizeof(struct s_UNIT_TYPE))].Sound = 134;
    _unit_type_table[(0x0A44 / sizeof(struct s_UNIT_TYPE))].Sound = 150;
    _unit_type_table[(0x0A68 / sizeof(struct s_UNIT_TYPE))].Sound = 116;
    _unit_type_table[(0x0A8C / sizeof(struct s_UNIT_TYPE))].Sound = 134;
    _unit_type_table[(0x0AB0 / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x0AD4 / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x0AF8 / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x0B1C / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x0B40 / sizeof(struct s_UNIT_TYPE))].Sound = 150;
    _unit_type_table[(0x0B64 / sizeof(struct s_UNIT_TYPE))].Sound = 214;
    _unit_type_table[(0x0B88 / sizeof(struct s_UNIT_TYPE))].Sound = 150;
    _unit_type_table[(0x0BAC / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x0BD0 / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x0BF4 / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x0C18 / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x0C3C / sizeof(struct s_UNIT_TYPE))].Sound = 150;
    _unit_type_table[(0x0C60 / sizeof(struct s_UNIT_TYPE))].Sound = 150;
    _unit_type_table[(0x0C84 / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x0CA8 / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x0CCC / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x0CF0 / sizeof(struct s_UNIT_TYPE))].Sound = 151;
    _unit_type_table[(0x0D14 / sizeof(struct s_UNIT_TYPE))].Sound = 150;
    _unit_type_table[(0x0D38 / sizeof(struct s_UNIT_TYPE))].Sound = 150;
    _unit_type_table[(0x0D5C / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x0D80 / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x0DA4 / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x0DC8 / sizeof(struct s_UNIT_TYPE))].Sound = 102;
    _unit_type_table[(0x0DEC / sizeof(struct s_UNIT_TYPE))].Sound = 151;
    _unit_type_table[(0x0E10 / sizeof(struct s_UNIT_TYPE))].Sound = 150;
    _unit_type_table[(0x0E34 / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x0E58 / sizeof(struct s_UNIT_TYPE))].Sound = 102;
    _unit_type_table[(0x0E7C / sizeof(struct s_UNIT_TYPE))].Sound = 134;
    _unit_type_table[(0x0EA0 / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x0EC4 / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x0EE8 / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x0F0C / sizeof(struct s_UNIT_TYPE))].Sound = 102;
    _unit_type_table[(0x0F30 / sizeof(struct s_UNIT_TYPE))].Sound = 151;
    _unit_type_table[(0x0F54 / sizeof(struct s_UNIT_TYPE))].Sound = 151;
    _unit_type_table[(0x0F78 / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x0F9C / sizeof(struct s_UNIT_TYPE))].Sound = 150;
    _unit_type_table[(0x0FC0 / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x0FE4 / sizeof(struct s_UNIT_TYPE))].Sound = 102;
    _unit_type_table[(0x1008 / sizeof(struct s_UNIT_TYPE))].Sound = 150;
    _unit_type_table[(0x102C / sizeof(struct s_UNIT_TYPE))].Sound = 150;
    _unit_type_table[(0x1050 / sizeof(struct s_UNIT_TYPE))].Sound = 150;
    _unit_type_table[(0x1074 / sizeof(struct s_UNIT_TYPE))].Sound = 150;
    _unit_type_table[(0x1098 / sizeof(struct s_UNIT_TYPE))].Sound = 150;
    _unit_type_table[(0x10BC / sizeof(struct s_UNIT_TYPE))].Sound = 150;
    _unit_type_table[(0x10E0 / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x1104 / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x1128 / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x114C / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x1170 / sizeof(struct s_UNIT_TYPE))].Sound = 151;
    _unit_type_table[(0x1194 / sizeof(struct s_UNIT_TYPE))].Sound = 150;
    _unit_type_table[(0x11B8 / sizeof(struct s_UNIT_TYPE))].Sound = 214;
    _unit_type_table[(0x11DC / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x1200 / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x1224 / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x1248 / sizeof(struct s_UNIT_TYPE))].Sound = 151;
    _unit_type_table[(0x126C / sizeof(struct s_UNIT_TYPE))].Sound = 151;
    _unit_type_table[(0x1290 / sizeof(struct s_UNIT_TYPE))].Sound = 150;
    _unit_type_table[(0x12B4 / sizeof(struct s_UNIT_TYPE))].Sound = 102;
    _unit_type_table[(0x12D8 / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x12FC / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x1320 / sizeof(struct s_UNIT_TYPE))].Sound = 132;
    _unit_type_table[(0x1344 / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x1368 / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x138C / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x13B0 / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x13D4 / sizeof(struct s_UNIT_TYPE))].Sound = 102;
    _unit_type_table[(0x13F8 / sizeof(struct s_UNIT_TYPE))].Sound = 151;
    _unit_type_table[(0x141C / sizeof(struct s_UNIT_TYPE))].Sound = 151;
    _unit_type_table[(0x1440 / sizeof(struct s_UNIT_TYPE))].Sound = 86;
    _unit_type_table[(0x1464 / sizeof(struct s_UNIT_TYPE))].Sound = 150;
    _unit_type_table[(0x1488 / sizeof(struct s_UNIT_TYPE))].Sound = 116;
    _unit_type_table[(0x14AC / sizeof(struct s_UNIT_TYPE))].Sound = 85;
    _unit_type_table[(0x14D0 / sizeof(struct s_UNIT_TYPE))].Sound = 85;
    _unit_type_table[(0x14F4 / sizeof(struct s_UNIT_TYPE))].Sound = 85;
    _unit_type_table[(0x1518 / sizeof(struct s_UNIT_TYPE))].Sound = 151;
    _unit_type_table[(0x153C / sizeof(struct s_UNIT_TYPE))].Sound = 149;
    _unit_type_table[(0x1560 / sizeof(struct s_UNIT_TYPE))].Sound = 85;
    _unit_type_table[(0x1584 / sizeof(struct s_UNIT_TYPE))].Sound = 162;
    _unit_type_table[(0x15A8 / sizeof(struct s_UNIT_TYPE))].Sound = 147;
    _unit_type_table[(0x15CC / sizeof(struct s_UNIT_TYPE))].Sound = 147;
    _unit_type_table[(0x15F0 / sizeof(struct s_UNIT_TYPE))].Sound = 130;
    _unit_type_table[(0x1614 / sizeof(struct s_UNIT_TYPE))].Sound = 213;
    _unit_type_table[(0x1638 / sizeof(struct s_UNIT_TYPE))].Sound = 131;
    _unit_type_table[(0x165C / sizeof(struct s_UNIT_TYPE))].Sound = 130;
    _unit_type_table[(0x1680 / sizeof(struct s_UNIT_TYPE))].Sound = 130;
    _unit_type_table[(0x16A4 / sizeof(struct s_UNIT_TYPE))].Sound = 130;
    _unit_type_table[(0x16C8 / sizeof(struct s_UNIT_TYPE))].Sound = 134;
    _unit_type_table[(0x16EC / sizeof(struct s_UNIT_TYPE))].Sound = 161;
    _unit_type_table[(0x1710 / sizeof(struct s_UNIT_TYPE))].Sound = 112;
    _unit_type_table[(0x1734 / sizeof(struct s_UNIT_TYPE))].Sound = 150;
    _unit_type_table[(0x1758 / sizeof(struct s_UNIT_TYPE))].Sound = 150;
    _unit_type_table[(0x177C / sizeof(struct s_UNIT_TYPE))].Sound = 147;
    _unit_type_table[(0x17A0 / sizeof(struct s_UNIT_TYPE))].Sound = 147;
    _unit_type_table[(0x17C4 / sizeof(struct s_UNIT_TYPE))].Sound = 130;
    _unit_type_table[(0x17E8 / sizeof(struct s_UNIT_TYPE))].Sound = 130;
    _unit_type_table[(0x180C / sizeof(struct s_UNIT_TYPE))].Sound = 130;
    _unit_type_table[(0x1830 / sizeof(struct s_UNIT_TYPE))].Sound = 102;
    _unit_type_table[(0x1854 / sizeof(struct s_UNIT_TYPE))].Sound = 113;
    _unit_type_table[(0x1878 / sizeof(struct s_UNIT_TYPE))].Sound = 150;
    _unit_type_table[(0x189C / sizeof(struct s_UNIT_TYPE))].Sound = 179;
    _unit_type_table[(0x18C0 / sizeof(struct s_UNIT_TYPE))].Sound = 131;
    _unit_type_table[(0x18E4 / sizeof(struct s_UNIT_TYPE))].Sound = 134;
    _unit_type_table[(0x1908 / sizeof(struct s_UNIT_TYPE))].Sound = 134;
    _unit_type_table[(0x192C / sizeof(struct s_UNIT_TYPE))].Sound = 147;
    _unit_type_table[(0x1950 / sizeof(struct s_UNIT_TYPE))].Sound = 135;
    _unit_type_table[(0x1974 / sizeof(struct s_UNIT_TYPE))].Sound = 135;
    _unit_type_table[(0x1998 / sizeof(struct s_UNIT_TYPE))].Sound = 210;
    _unit_type_table[(0x19BC / sizeof(struct s_UNIT_TYPE))].Sound = 147;
    _unit_type_table[(0x19E0 / sizeof(struct s_UNIT_TYPE))].Sound = 213;
    _unit_type_table[(0x1A04 / sizeof(struct s_UNIT_TYPE))].Sound = 165;
    _unit_type_table[(0x1A28 / sizeof(struct s_UNIT_TYPE))].Sound = 114;
    _unit_type_table[(0x1A4C / sizeof(struct s_UNIT_TYPE))].Sound = 161;
    _unit_type_table[(0x1A70 / sizeof(struct s_UNIT_TYPE))].Sound = 161;
    _unit_type_table[(0x1A94 / sizeof(struct s_UNIT_TYPE))].Sound = 192;
    _unit_type_table[(0x1AB8 / sizeof(struct s_UNIT_TYPE))].Sound = 8;
    _unit_type_table[(0x1ADC / sizeof(struct s_UNIT_TYPE))].Sound = 8;
    _unit_type_table[(0x1B00 / sizeof(struct s_UNIT_TYPE))].Sound = 8;
    _unit_type_table[(0x1B24 / sizeof(struct s_UNIT_TYPE))].Sound = 165;
    _unit_type_table[(0x1B48 / sizeof(struct s_UNIT_TYPE))].Sound = 130;
    _unit_type_table[(0x1B6C / sizeof(struct s_UNIT_TYPE))].Sound = 182;
    _unit_type_table[(0x1B90 / sizeof(struct s_UNIT_TYPE))].Sound = 112;

    _unit_type_table[ToIndex(EUnitType::Nagas)].Sound = 146;


    LOG_DEBUG(LOG_CAT_GENERAL, "DEBUG: [%s, %d]: END: Patch_Units_Upkeep_And_Sound()", __FILE__, __LINE__);

}


// WZD o121p14
// drake178: CTY_RemoveMessages()
/*
OON XREF: CTY_Remove()

drake178: ; removes any messages related to the city from the finished building message queue
drake178: ; BUG: fails to copy the subsequent records properly, resulting in mismatched reports

*/
void City_Delete_Building_Complete_Messages(int16_t city_idx)
{
    int16_t itr1;  // _DX_
    int16_t itr2;  // _SI_

    itr1 = 0;

    while(g_bldg_msg_ctr > itr1)
    {
        // ¿ shift the city_idx for the messages down 1 in preparation for shifting down all the cities in the city structures array ?
        if(MSG_Building_Complete[itr1].city_idx > city_idx)
        {
            MSG_Building_Complete[itr1].city_idx = (MSG_Building_Complete[itr1].city_idx - 1);
        }
        else
        {
            if(MSG_Building_Complete[itr1].city_idx == city_idx)
            {
                itr2 = itr1;

                /* OGBUG  shifts only the city_idx bytes of the following records down, leaving each record's bldg_type_idx in place, and then goes on to the next index without re-testing the record that moved in: */
                /* OGBUG  every later notice is shown for the city of the record after it, and one city index is not decremented */
                /* OGBUG  with g_bldg_msg_ctr == 20 the last step reads MSG_Building_Complete[20].city_idx, which in the OG is MSG_BldLost_Count (the next byte in dseg) */
                while(g_bldg_msg_ctr > itr2)
                {
                    // MSG_Building_Complete[itr2].city_idx = MSG_Building_Complete[(itr2 + 1)].city_idx;
                    /* HACK */  MSG_Building_Complete[itr2].city_idx = (((itr2 + 1) < 20) ? MSG_Building_Complete[(itr2 + 1)].city_idx : (int8_t)MSG_BldLost_Count);  /* bounded: [20] is MSG_BldLost_Count in the OG's dseg */
                    // OGBUG: DNE  MSG_Building_Complete[itr2].bldg_type_idx = MSG_Building_Complete[(itr2 + 1)].bldg_type_idx;
                    itr2++;
                }

                g_bldg_msg_ctr--;
            }
        }

        // @@Next_Message
        itr1++;
    }

}



/*
    WIZARDS.EXE  ovr140
*/

// WZD o140p01
void All_City_Calculations(void)
{
    int16_t itr_cities = 0;

    for(itr_cities = 0; itr_cities < _cities; itr_cities++)
    {
        OldGameBridge::UpdateTown(itr_cities);
    }

}


// WZD o140p02
// drake178: MSG_Clear()
// MoO2  Module: REPORT  Initialize_Reports_()
// ... memset_(_something_interesting_happened, 8, 0);
/*
    Unit: Lost, Killed
    UE, CE, OE: Lost
    City: Loss, Gain
    City: Grow, Shrink
    Building: Lost

    does not reset g_bldg_msg_ctr
*/
void Initialize_Reports(void)
{
    msg_unit_lost_ctr = 0;
    MSG_UnitKilled_Count = 0;
    MSG_UEsLost_Count = 0;
    MSG_CEsLost_Count = 0;
    MSG_GEs_Lost = 0;
    MSG_CityGrowth_Count = 0;
    MSG_CityDeath_Count = 0;
    MSG_BldLost_Count = 0;
    MSG_CityLost_Count = 0;
    MSG_CityGained_Count = 0;
}


// WZD o140p06
// drake178: WIZ_ProcessUpkeep()
/*
    Applies Upkeeps to Gold and Mana
    updates _players[itr].gold_reserve
    updates _players[itr].mana_reserve

*/
void Players_Apply_Upkeeps(void)
{
    int16_t excess_foods[NUM_PLAYERS] = { 0, 0, 0, 0, 0, 0 };
    int16_t mana_upkeeps[NUM_PLAYERS] = { 0, 0, 0, 0, 0, 0 };
    int16_t gold_upkeeps[NUM_PLAYERS] = { 0, 0, 0, 0, 0, 0 };
    int16_t food_upkeep = 0;
    int16_t itr = 0;  // _DI_

    for(itr = 0; itr < NUM_PLAYERS; itr++)
    {

        excess_foods[itr] = 0;

    }

    for(itr = 0; itr < _cities; itr++)
    {

        if(
            // (_CITIES[itr].owner_idx != ST_UNDEFINED)
            /* CLAUDE */ /* REBUG */ (_CITIES[itr].owner_idx > ST_UNDEFINED)  /* asm: cmp [es:bx+s_CITY.owner_idx], e_ST_UNDEFINED_DB / jle @@NextCity */
            &&
            (_CITIES[itr].food_units > _CITIES[itr].population)
        )
        {

            excess_foods[_CITIES[itr].owner_idx] += (_CITIES[itr].food_units - _CITIES[itr].population);

        }

    }

    for(itr = 0; itr < _num_players; itr++)
    {
        const FSeatGuard Seat(itr);

        food_upkeep = OldGameBridge::GetArmyFoodUpkeep(itr);

        if(
            (excess_foods[itr] < food_upkeep)
            &&
            (itr == HUMAN_PLAYER_IDX)
        )
        {

            WIZ_MatchFoodUpkeep(itr, excess_foods[itr], food_upkeep);

        }

        gold_upkeeps[itr] = OldGameBridge::GetArmyGoldUpkeep(itr);

        if(
            (gold_upkeeps[itr] > _players[itr].gold_reserve)
            &&
            (itr == HUMAN_PLAYER_IDX)
        )
        {

            gold_upkeeps[itr] = WIZ_MatchGoldUpkeep(itr, gold_upkeeps[itr]);

        }


        mana_upkeeps[itr] = OldGameBridge::GetManaUpkeep(itr);

        if(
            (mana_upkeeps[itr] > _players[itr].mana_reserve)
            &&
            (itr == HUMAN_PLAYER_IDX)
        )
        {

            mana_upkeeps[itr] = WIZ_MatchManaUpkeep(itr, mana_upkeeps[itr]);

        }

        OldGameBridge::PayUpkeep(itr, gold_upkeeps[itr], mana_upkeeps[itr]);

    }

}


// WZD o140p07
// drake178: WIZ_MatchFoodUpkeep()
/*
attempts to disband non-hero, non-transport normal
units until the food upkeep matches or is less than
the food income

inherits a severe BUG from UNIT_GetDependants
*/
/*

IIF
if((excess_foods[itr] < food_upkeep) && (itr == HUMAN_PLAYER_IDX))
...when Food is negative...

*/
void WIZ_MatchFoodUpkeep(int16_t player_idx, int16_t food_excess, int16_t food_upkeep)
{
    int16_t troops[MAX_STACK] = { 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    int16_t itr_troops = 0;
    int16_t troop_count = 0;
    int16_t itr_units = 0;  // _SI_

    for(itr_units = (_units - 1); ((itr_units > -1) && (food_upkeep > food_excess)); itr_units--)
    {

        // just Normal/Regular units
        if(
            (_UNITS[itr_units].owner_idx == player_idx)
            &&
            ((_unit_type_table[_UNITS[itr_units].type].Abilities & UA_FANTASTIC) == 0)
            &&
            (_UNITS[itr_units].type > ToIndex(EUnitType::HeroChosen))
            &&
            (_unit_type_table[_UNITS[itr_units].type].Transport == 0)
        )
        {
            food_upkeep--;
            UNIT_GetDependants(itr_units, &troop_count, &troops[0]);
            if(troop_count > 0)
            {
                for(itr_troops = 0; itr_troops < troop_count; itr_troops++)
                {
                    /* OGBUG  tests the carrier (itr_units), not troops[itr_troops] */
                    if(
                        ((_unit_type_table[_UNITS[itr_units].type].Abilities & UA_FANTASTIC) == 0)
                        && 
                        (_UNITS[itr_units].type > ToIndex(EUnitType::HeroChosen))
                    )
                    {
                        food_upkeep--;
                    }
                    /* OGBUG  reports the carrier's type, not the dependant's */
                    if(
                        (msg_unit_lost_ctr < 20)
                        &&
                        (player_idx == HUMAN_PLAYER_IDX)
                    )
                    {
                        msg_unit_lost[msg_unit_lost_ctr].Unit_Type = _UNITS[itr_units].type;
                        msg_unit_lost[msg_unit_lost_ctr].Cause = 4;
                        msg_unit_lost_ctr++;
                    }
                    OldGameBridge::KillUnit(troops[itr_troops], EUnitLoss::Killed);
                }
            }

            if(
                (msg_unit_lost_ctr < 20)
                &&
                (player_idx == HUMAN_PLAYER_IDX)
            )
            {
                msg_unit_lost[msg_unit_lost_ctr].Unit_Type = _UNITS[itr_units].type;
                msg_unit_lost[msg_unit_lost_ctr].Cause = 0;
                msg_unit_lost_ctr++;
            }

            OldGameBridge::KillUnit(itr_units, EUnitLoss::Dismissed);
            
        }

    }

}


// WZD o140p08
// drake178: WIZ_MatchGoldUpkeep()
int16_t WIZ_MatchGoldUpkeep(int16_t player_idx, int16_t gold_upkeep)
{
    int16_t troops[MAX_STACK] = { 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    int16_t itr_troops = 0;
    int16_t troop_count = 0;
    int16_t unit_gold_upkeep = 0;
    int16_t itr_units = 0;  // _SI_

    for(itr_units = (_units - 1); ((itr_units > -1) && (_players[player_idx].gold_reserve < gold_upkeep)); itr_units--)
    {
        if(
            (_UNITS[itr_units].owner_idx == player_idx) &&
            ((_unit_type_table[_UNITS[itr_units].type].Abilities & UA_FANTASTIC) == 0) &&
            (_UNITS[itr_units].type > ToIndex(EUnitType::HeroChosen)) &&
            (_unit_type_table[_UNITS[itr_units].type].Transport == 0)
        )
        {
            
            unit_gold_upkeep = OldGameBridge::GetUnitGoldUpkeep(itr_units);

            if(unit_gold_upkeep > 0)
            {
                gold_upkeep -= unit_gold_upkeep;

                UNIT_GetDependants(itr_units, &troop_count, &troops[0]);

                if(troop_count > 0)
                {
                    for(itr_troops = 0; itr_troops < troop_count; itr_troops++)
                    {

                        gold_upkeep -= OldGameBridge::GetUnitGoldUpkeep(troops[itr_troops]);
                        
                        if(
                            (msg_unit_lost_ctr < 20) &&
                            (player_idx == HUMAN_PLAYER_IDX)
                        )
                        {
                            msg_unit_lost[msg_unit_lost_ctr].Unit_Type = _UNITS[itr_units].type;
                            msg_unit_lost[msg_unit_lost_ctr].Cause = 4;
                            msg_unit_lost_ctr++;
                        }
                        OldGameBridge::KillUnit(troops[itr_troops], EUnitLoss::Killed);

                    }
                }

                if(
                    (msg_unit_lost_ctr < 20) &&
                    (player_idx == HUMAN_PLAYER_IDX)
                )
                {
                    msg_unit_lost[msg_unit_lost_ctr].Unit_Type = _UNITS[itr_units].type;
                    msg_unit_lost[msg_unit_lost_ctr].Cause = 1;
                    msg_unit_lost_ctr++;
                }

                OldGameBridge::KillUnit(itr_units, EUnitLoss::Dismissed);

            }
        }
    }

    return gold_upkeep;
}


// WZD o140p09
// drake178: WIZ_MatchManaUpkeep()
int16_t WIZ_MatchManaUpkeep(int16_t player_idx, int16_t mana_upkeep)
{
    int16_t expense_type = 0;
    int16_t expense_types_checked = 0;
    int16_t mana_expense_type[4] = { 0, 0, 0, 0 };
    int16_t itr = 0;

    expense_types_checked = 0;

    for(itr = 0; itr < 4; itr++)
    {
        mana_expense_type[itr] = 0;
    }

    while((_players[player_idx].mana_reserve < mana_upkeep) && (expense_types_checked < 4))
    {
        expense_types_checked++;

        expense_type = (Random(4) - 1);

        while(mana_expense_type[expense_type] > 0)
        {
            expense_type = ((expense_type + 1) % 4);
        }

        switch(expense_type)
        {
            case 0:
            {
                mana_upkeep = Remove_Unit_Enchantments_For_Upkeep(player_idx, mana_upkeep);  /* CLAUDE */  /* asm loc_C4EE6: push _SI_mana_upkeep / push _DI_player_idx / call WIZ_RemoveUEs / mov _SI_mana_upkeep, ax - was a TODO */
                mana_expense_type[0] = 1;
            } break;
            case 1:
            {
                mana_upkeep = Remove_City_Enchantments_For_Upkeep(player_idx, mana_upkeep);  /* CLAUDE */  /* asm loc_C4EF8: push _SI_mana_upkeep / push _DI_player_idx / call WIZ_RemoveCEs / mov _SI_mana_upkeep, ax - was a TODO */
                mana_expense_type[1] = 1;
            } break;
            case 2:
            {
                mana_upkeep = Remove_Overland_Enchantments_For_Upkeep(player_idx, mana_upkeep);  /* CLAUDE */  /* asm loc_C4F0A: push _SI_mana_upkeep / push _DI_player_idx / call WIZ_RemoveGEs / mov _SI_mana_upkeep, ax - was a TODO */
                mana_expense_type[2] = 1;
            } break;
            case 3:
            {
                mana_upkeep = WIZ_DisbandSummons(player_idx, mana_upkeep);
                mana_expense_type[3] = 1;
            } break;
        }
    }

    return mana_upkeep;
}


// WZD o140p10
// drake178: WIZ_DisbandSummons()
int16_t WIZ_DisbandSummons(int16_t player_idx, int16_t mana_upkeep)
{
    int16_t troops[MAX_STACK] = { 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    int16_t Channeler_Divisor = 0;
    int16_t itr_troops = 0;
    int16_t troop_count = 0;
    int16_t itr_units = 0;  // _SI_

    if(_players[player_idx].channeler > 0)
    {
        Channeler_Divisor = 2;
    }
    else
    {
        Channeler_Divisor = 1;
    }

    /* OGBUG  should be `itr_units = (_units - 1)`, not `itr_units = _units` */
    for(itr_units = _units; ((itr_units > -1) && (_players[player_idx].mana_reserve < mana_upkeep)); itr_units--)
    {
        if(
            (_UNITS[itr_units].owner_idx == player_idx) &&
            ((_unit_type_table[_UNITS[itr_units].type].Abilities & UA_FANTASTIC) != 0)
        )
        {
            
            mana_upkeep -= (OldGameBridge::GetUnitManaUpkeep(itr_units) / Channeler_Divisor);

            UNIT_GetDependants(itr_units, &troop_count, &troops[0]);

            if(troop_count > 0)
            {
                for(itr_troops = 0; itr_troops < troop_count; itr_troops++)
                {

                    mana_upkeep -= (OldGameBridge::GetUnitManaUpkeep(troops[itr_troops]) / Channeler_Divisor);
                    
                    if(
                        (msg_unit_lost_ctr < 20) &&
                        (player_idx == HUMAN_PLAYER_IDX)
                    )
                    {
                        msg_unit_lost[msg_unit_lost_ctr].Unit_Type = _UNITS[troops[itr_troops]].type;
                        msg_unit_lost[msg_unit_lost_ctr].Cause = 4;
                        msg_unit_lost_ctr++;
                    }
                    OldGameBridge::KillUnit(troops[itr_troops], EUnitLoss::Killed);

                }
            }

            if(
                (msg_unit_lost_ctr < 20) &&
                (player_idx == HUMAN_PLAYER_IDX)
            )
            {
                msg_unit_lost[msg_unit_lost_ctr].Unit_Type = _UNITS[itr_units].type;
                msg_unit_lost[msg_unit_lost_ctr].Cause = 2;
                msg_unit_lost_ctr++;
            }
            OldGameBridge::KillUnit(itr_units, EUnitLoss::Dismissed);

        }
    }

    return mana_upkeep;
}


// WZD o140p11
// drake178: WIZ_RemoveCEs()
/*
mana shortfall: while the player's mana_reserve is below mana_upkeep, goes through the cities and, wherever the player has city enchantments, drops all of them
mana_upkeep is reduced by what they cost (halved for a Channeler); the human gets a 'city enchantments lost' notice per city (up to 20)
returns the reduced mana_upkeep
*/
int16_t Remove_City_Enchantments_For_Upkeep(int16_t player_idx, int16_t mana_upkeep)
{
    int16_t city_idx = 0;
    int16_t enchantments_upkeep = 0;
    TOldTownField<int8_t> * city_enchantments = NULL;
    int16_t channeler_divisor = 0;
    int16_t itr_enchantments = 0;  // _DI_

    if(_players[player_idx].channeler > 0)
    {

        channeler_divisor = 2;

    }
    else
    {

        channeler_divisor = 1;

    }

    for(city_idx = 0; ((city_idx < _cities) && (_players[player_idx].mana_reserve < mana_upkeep)); city_idx++)
    {

        enchantments_upkeep = (OldGameBridge::GetTownEnchantmentUpkeep(city_idx, player_idx) / channeler_divisor);

        if(enchantments_upkeep > 0)
        {

            mana_upkeep -= enchantments_upkeep;

            city_enchantments = &_CITIES[city_idx].enchantments[0];

            for(itr_enchantments = 0; itr_enchantments < NUM_CITY_ENCHANTMENTS; itr_enchantments++)
            {

                if(city_enchantments[itr_enchantments] == (player_idx + 1))
                {

                    city_enchantments[itr_enchantments] = 0;

                }

            }

            if(
                (player_idx == HUMAN_PLAYER_IDX)
                &&
                (MSG_CEsLost_Count < 20)
            )
            {

                MSG_CEsLost_Array[MSG_CEsLost_Count] = (uint8_t)city_idx;

                MSG_CEsLost_Count++;

            }

        }

    }

    return mana_upkeep;

}


// WZD o140p12
// drake178: WIZ_RemoveGEs()
/*
mana shortfall: if the player has overland enchantments, drops all of them, and reduces mana_upkeep by what they cost (halved for a Channeler)
the human gets the 'overland enchantments lost' notice
returns the reduced mana_upkeep
*/
int16_t Remove_Overland_Enchantments_For_Upkeep(int16_t player_idx, int16_t mana_upkeep)
{
    int16_t overland_enchantments_upkeep = 0;
    uint8_t * overland_enchantments = NULL;
    int16_t channeler_divisor = 0;
    int16_t itr_enchantments = 0;  // _SI_

    if(_players[player_idx].channeler > 0)
    {

        channeler_divisor = 2;

    }
    else
    {

        channeler_divisor = 1;

    }

    overland_enchantments_upkeep = (Player_Overland_Enchantments_Upkeep(player_idx) / channeler_divisor);

    if(overland_enchantments_upkeep > 0)
    {

        mana_upkeep -= overland_enchantments_upkeep;

        overland_enchantments = &_players[player_idx].Globals[0];

        for(itr_enchantments = 0; itr_enchantments < NUM_OVERLAND_ENCHANTMENTS; itr_enchantments++)
        {

            if(overland_enchantments[itr_enchantments] > 0)
            {

                overland_enchantments[itr_enchantments] = 0;

            }

        }

        if(player_idx == HUMAN_PLAYER_IDX)
        {

            MSG_GEs_Lost = ST_TRUE;

        }

    }

    return mana_upkeep;

}


// WZD o140p13
// drake178: WIZ_RemoveUEs()
/*
mana shortfall: while the player's mana_reserve is below mana_upkeep, goes through the player's units and drops every enchantment from each unit whose upkeep is more than its own
    (a fantastic unit's base upkeep is taken off first; both halved for a Channeler)
mana_upkeep is reduced by the enchantments' upkeep; the human gets a 'unit enchantments lost' notice per unit (up to 20)
returns the reduced mana_upkeep
*/
int16_t Remove_Unit_Enchantments_For_Upkeep(int16_t player_idx, int16_t mana_upkeep)
{
    int16_t unit_idx = 0;
    int16_t enchantments_upkeep = 0;
    uint16_t niu_local = 0;
    int16_t channeler_divisor = 0;

    if(_players[player_idx].channeler > 0)
    {

        channeler_divisor = 2;

    }
    else
    {

        channeler_divisor = 1;

    }

    niu_local = 38352;  /* asm: mov [bp+UU_Local_Offset], 95D0h - stored, never read */

    for(unit_idx = 0; ((unit_idx < _units) && (_players[player_idx].mana_reserve < mana_upkeep)); unit_idx++)
    {

        if(_UNITS[unit_idx].owner_idx == player_idx)
        {

            enchantments_upkeep = (OldGameBridge::GetUnitManaUpkeep(unit_idx) / channeler_divisor);

            if((_unit_type_table[_UNITS[unit_idx].type].Abilities & UA_FANTASTIC) != 0)
            {

                enchantments_upkeep -= (_unit_type_table[_UNITS[unit_idx].type].Upkeep / channeler_divisor);

            }

            if(enchantments_upkeep > 0)
            {

                mana_upkeep -= enchantments_upkeep;

                _UNITS[unit_idx].enchantments = 0;

                /* OGBUG  a no-op: mutations is a signed byte, so after cbw the 0x4000 test is bit 7 (C_STASISLINGER), and the store writes the byte back unchanged - whatever this was meant to clear stays */
                if((_UNITS[unit_idx].mutations & 0x4000) != 0)
                {

                    _UNITS[unit_idx].mutations = _UNITS[unit_idx].mutations;

                }

                if(
                    (player_idx == HUMAN_PLAYER_IDX)
                    &&
                    (MSG_UEsLost_Count < 20)
                )
                {

                    MSG_UEsLost_Array[MSG_UEsLost_Count] = (uint8_t)unit_idx;

                    MSG_UEsLost_Count++;

                }

            }

        }

    }

    return mana_upkeep;

}


// WZD o140p14
// drake178: N/A  sub_C538E()
/*
NIU  nothing in WIZARDS.EXE calls it (its thunk, sub_35F01, has no callers)
how much gold the human is short: army gold upkeep - (city gold income + gold_reserve), or 0
*/
int16_t Human_Gold_Upkeep_Shortfall__NIU(void)
{
    int16_t army_gold_upkeep = 0;
    int16_t city_idx = 0;  // _SI_
    int16_t city_gold_income = 0;  // _DI_

    city_gold_income = 0;

    for(city_idx = 0; city_idx < _cities; city_idx++)
    {

        if(_CITIES[city_idx].owner_idx == HUMAN_PLAYER_IDX)
        {

            city_gold_income += _CITIES[city_idx].gold_units;

        }

    }

    army_gold_upkeep = OldGameBridge::GetArmyGoldUpkeep(HUMAN_PLAYER_IDX);

    if((city_gold_income + _players[HUMAN_PLAYER_IDX].gold_reserve) < army_gold_upkeep)
    {

        return (army_gold_upkeep - city_gold_income - _players[HUMAN_PLAYER_IDX].gold_reserve);

    }
    else
    {

        return 0;

    }

}


// WZD o140p15
// drake178: N/A  sub_C53FA()
/*
NIU  nothing in WIZARDS.EXE calls it (its thunk, sub_35F06, has no callers)
how much mana the human is short: armies + enchantments mana upkeep - (mana income + mana_reserve), or 0
*/
int16_t Human_Mana_Upkeep_Shortfall__NIU(void)
{
    int16_t mana_income = 0;  // _SI_
    int16_t mana_upkeep = 0;  // _DI_

    OldGameBridge::UpdateMagicPower();

    mana_income = ((_players[HUMAN_PLAYER_IDX].mana_ratio * _players[HUMAN_PLAYER_IDX].Power_Base) / 100);

    mana_upkeep = OldGameBridge::GetManaUpkeep(HUMAN_PLAYER_IDX);

    if((mana_income + _players[HUMAN_PLAYER_IDX].mana_reserve) < mana_upkeep)
    {

        return (mana_upkeep - mana_income - _players[HUMAN_PLAYER_IDX].mana_reserve);

    }
    else
    {

        return 0;

    }

}


// WZD o140p16
void Apply_City_Changes(void)
{
    OldGameBridge::GrowTowns();
    Volcano_Counts();
}


// WZD o140p17
// drake178: WIZ_SkillFromHeroes()
int16_t Player_Hero_Casting_Skill(int16_t player_idx)
{
    int16_t heroes_spell_casting_skill_points;
    int16_t half_hero_spell_casting_skill_points;
    int16_t itr_heroes;  // _DI_

    half_hero_spell_casting_skill_points = 0;
    heroes_spell_casting_skill_points = 0;

    for(itr_heroes = 0; itr_heroes < NUM_HEROES; itr_heroes++)
    {
        if(
            (_players[player_idx].Heroes[itr_heroes].unit_idx > -1) &&
            (_UNITS[_players[player_idx].Heroes[itr_heroes].unit_idx].wx == _FORTRESSES[player_idx].wx) &&
            (_UNITS[_players[player_idx].Heroes[itr_heroes].unit_idx].wy == _FORTRESSES[player_idx].wy) &&
            (_UNITS[_players[player_idx].Heroes[itr_heroes].unit_idx].wp == _FORTRESSES[player_idx].wp)
        )
        {
            Load_Battle_Unit(_players[player_idx].Heroes[itr_heroes].unit_idx, global_battle_unit);

            half_hero_spell_casting_skill_points = (global_battle_unit->mana_max / 2);

            heroes_spell_casting_skill_points += half_hero_spell_casting_skill_points;
        }
    }

    return heroes_spell_casting_skill_points;
}


// WZD o140p18
/*
    IDK, but pretty sure this is what progresses spell casting

    sets
        _players[itr_players].Skill_Left
        _players[itr_players].Nominal_Skill
        _players[itr_players].casting_cost_remaining
        _players[itr_players].mana_reserve

Next_Turn_Proc()
    Next_Turn_Calc()
        All_Players_Apply_Spell_Casting()

*/
void All_Players_Apply_Spell_Casting(void)
{
    int16_t itr_players = 0;  // _SI_
    int16_t magic_units = 0;  // _DI_

    for(itr_players = 0; itr_players < _num_players; itr_players++)
    {
        const FSeatGuard Seat(itr_players);

        if(
            (g_timestop_player_num == 0)
            ||
            (itr_players + 1) == g_timestop_player_num
        )
        {

            _players[itr_players].Skill_Left += Player_Hero_Casting_Skill(itr_players);

            _players[itr_players].Nominal_Skill = OldGameBridge::GetCastingSkill(itr_players);

            if(_players[itr_players].casting_spell_idx > 0)
            {

                if(_players[itr_players].Skill_Left > _players[itr_players].mana_reserve)
                {
                    magic_units = _players[itr_players].mana_reserve;
                }
                else
                {
                    magic_units = _players[itr_players].Skill_Left;
                }

                if(_players[itr_players].casting_cost_remaining < magic_units)
                {
                    magic_units = _players[itr_players].casting_cost_remaining;
                }

                // Sup, logic?
                if(
                    (itr_players == HUMAN_PLAYER_IDX)
                    ||
                    (_players[itr_players].casting_spell_idx != ToIndex(ESpell::SpellOfReturn))
                )
                {

                    _players[itr_players].casting_cost_remaining -= magic_units;

                    _players[itr_players].mana_reserve -= magic_units;

                }
                else
                {
                    /*
                        (itr_players != HUMAN_PLAYER_IDX)
                        &&
                        (_players[itr_players].casting_spell_idx == ESpell::SpellOfReturn)
                    */

                    _players[itr_players].casting_cost_remaining = static_cast<uint16_t>(std::max(_players[itr_players].casting_cost_remaining - _players[itr_players].Nominal_Skill, 0));

                    _players[itr_players].mana_reserve -= _players[itr_players].Nominal_Skill;

                    /* CLAUDE */  // SETMIN(_players[itr_players].mana_reserve, 0);
                    /* CLAUDE */  /* REBUG */  // mana_reserve is uint16_t in ReMoM, so the SETMIN never fired; the asm (ovr140/All_Players_Apply_Spell_Casting.asm 148-154 'cmp [mana_reserve], 0 / jge') is a signed compare
                    if(_players[itr_players].mana_reserve < 0)
                    {
                        _players[itr_players].mana_reserve = 0;
                    }


                }

                magic_units = 0;

                _players[itr_players].Skill_Left = 0;

                if(_players[itr_players].casting_cost_remaining > 0)
                {

                    if(_players[itr_players].Nominal_Skill > _players[itr_players].mana_reserve)
                    {

                        magic_units = _players[itr_players].mana_reserve;

                    }
                    else
                    {

                        magic_units = _players[itr_players].Nominal_Skill;

                    }

                    if(_players[itr_players].casting_cost_remaining < magic_units)
                    {

                        magic_units = _players[itr_players].casting_cost_remaining;

                    }

                    if((_players[itr_players].casting_cost_remaining - magic_units) == 0)
                    {

                        _players[itr_players].casting_cost_remaining -= magic_units;

                        _players[itr_players].mana_reserve -= magic_units;

                        _players[itr_players].Skill_Left = -(magic_units);

                    }

                }

            }

            if(_players[itr_players].Skill_Left < 0)
            {
                _players[itr_players].Skill_Left += _players[itr_players].Nominal_Skill;
            }
            else
            {
                _players[itr_players].Skill_Left = _players[itr_players].Nominal_Skill;
            }

        }

    }

}


// WZD o140p19
namespace
{

// The decision makers only answer. Who pays and gets it is decided here.
void OfferItem(int16_t player_idx)
{
    int16_t item_idx = OldGameBridge::MakeItemForMerchant();
    if(item_idx == ST_UNDEFINED)
    {
        return;     // no room for one more item
    }
    s_WIZARD & player = _players[player_idx];
    const FItem Item = OldGameBridge::ReadItemAt(item_idx);
    // Original bug: he only comes to those who have three times the price.
    if(player.gold_reserve < (Item.Cost * 3))
    {
        OldGameBridge::RemoveItem(item_idx);
        return;
    }
    const int Cost = (player.charismatic > 0) ? (Item.Cost / 2) : Item.Cost;
    if(!OldGameBridge::MakeDecisionMaker(player_idx)->BuyItem({Item, Cost}))
    {
        OldGameBridge::RemoveItem(item_idx);
        return;
    }
    player.gold_reserve -= Cost;
    // Only a person gets here so far. A computer player will need another way to put it into the vault.
    Dissolve_Main_Screen();
    Process_Item_Pool(1, &item_idx);
    current_screen = scr_Main_Screen;
}


void OfferMercenaries(int16_t player_idx)
{
    const std::optional<FMercenaryOffer> Offer = OldGameBridge::RollMercenaries(player_idx);
    if(!Offer || ((_units + Offer->Count) >= 1000) || !OldGameBridge::MakeDecisionMaker(player_idx)->HireMercenaries(*Offer))
    {
        return;
    }
    _players[player_idx].gold_reserve -= Offer->Cost;
    const s_FORTRESS & fortress = _FORTRESSES[player_idx];
    for(int Count = 0; Count < Offer->Count; Count++)
    {
        OldGameBridge::CreateUnit(Offer->Type, player_idx, fortress.wx, fortress.wy, fortress.wp);
        s_UNIT & unit = _UNITS[(_units - 1)];
        unit.Level = Offer->Level;
        unit.XP = TBL_Experience[Offer->Level];
        unit.Finished = ST_FALSE;
        unit.moves2 = unit.moves2_max;
        Evict_Weakest_Unit((_units - 1));
    }
    if(player_idx == HUMAN_PLAYER_IDX)
    {
        _active_world_x = fortress.wx;
        _active_world_y = fortress.wy;
        _map_plane = fortress.wp;
        o62p01_empty_function(player_idx);
    }
}


void OfferHero(int16_t player_idx)
{
    const int16_t hero_slot = OldGameBridge::FindFreeHeroSlot(player_idx);
    const int16_t unit_type = OldGameBridge::PickRandomHero(player_idx, false, 0);
    if((hero_slot == ST_UNDEFINED) || (unit_type == ST_UNDEFINED))
    {
        return;
    }
    s_WIZARD & player = _players[player_idx];
    const bool bIsPerson = (player_idx == HUMAN_PLAYER_IDX);
    // Original bugs: a computer player does not pay for the level, and a person has to have the full price, also when he only pays half of it.
    const int BaseCost = _unit_type_table[unit_type].cost;
    const int FullCost = bIsPerson ? (BaseCost + ((OldGameBridge::GetLevelOfNewHero(player_idx, unit_type) * BaseCost) / 4)) : BaseCost;
    const int Cost = (player.charismatic > 0) ? (FullCost / 2) : FullCost;
    const bool bCanPay = (player.gold_reserve >= (bIsPerson ? FullCost : Cost));

    const std::unique_ptr<IDecisionMaker> Decisions = OldGameBridge::MakeDecisionMaker(player_idx);
    if(!bCanPay || !Decisions->HireHero({static_cast<EUnitType>(unit_type), Cost}))
    {
        if(bIsPerson)
        {
            OldGameBridge::RefuseHero(player_idx, unit_type);
        }
        return;
    }
    player.gold_reserve -= Cost;
    OldGameBridge::AddAcceptedHero(player_idx, unit_type);
    OldGameBridge::NameNewHero(*Decisions, player_idx, hero_slot, unit_type);
}

} // namespace


/**
 * @brief Evaluates and processes periodic item, mercenary, and hero offers for each wizard.
 *
 * @details
 * Iterates all active players and runs three independent offer pipelines:
 * merchant item offers, mercenary offers, and hero-for-hire offers.
 *
 * High-level sequence per player:
 * 1. Skip players currently casting @c ESpell::SpellOfReturn or with inactive fortress.
 * 2. Item offer branch (human player path):
 *    - Compute chance from fame/famous status.
 *    - Optionally force via debug trigger.
 *    - Generate a random item with @c Make_Item().
 *    - Price at 3x item cost (halved if charismatic), then show merchant popup.
 *    - Remove generated item if the player cannot afford the pre-discount price.
 * 3. Mercenary offer branch (all players if unit cap allows):
 *    - Compute chance from fame/famous plus AI bonus.
 *    - Optionally force via debug trigger.
 *    - Generate mercenary offer via @c RollMercenaries().
 *    - If accepted/auto-accepted and affordable, deduct gold, create units at
 *      fortress location, initialize level/xp/moves, and enforce stack limits
 *      with @c Evict_Weakest_Unit().
 * 4. Hero offer branch:
 *    - Compute chance from fame/famous, AI bonus, and current hero count divisor.
 *    - Optionally force via debug trigger.
 *    - If triggered and under unit cap, resolve hero slot + random hero type,
 *      then route through human popup or AI acceptance path.
 *
 * @return This function returns no value.
 *
 * @note Offer probability uses integer arithmetic and is clamped to a minimum
 *       baseline with @c SETMAX(..., 10) at multiple stages.
 * @note The local @c player_fame value is refreshed in the human-item branch,
 *       then reused in later branches for the current loop iteration.
 * @note Debug triggers (@c DBG_trigger_offer_item, @c DBG_trigger_offer_merc,
 *       @c DBG_trigger_offer_hero) force corresponding offer checks and grant
 *       temporary human gold for testing.
 * @note Merchant affordability check is performed before charismatic discount,
 *       preserving historical behavior.
 * @note Mercenary generated coordinates are overwritten with fortress
 *       coordinates before unit creation.
 *
 * @see Player_Fame(), Make_Item(), Merchant_Popup(), RollMercenaries(),
 *      Hire_Merc_Popup(), CreateUnit(), Evict_Weakest_Unit(),
 *      Hero_Slot_Open(), Pick_Random_Hero(), Hire_Hero_Popup(), AI_Accept_Hero()
 */
// player_fame: OGBUG  only set for a person, the computer players get what the last person had
static void Determine_Offer_For(int16_t itr_players, int16_t & player_fame)
{
    int16_t offer_chance_pct = 0;

    if(_players[itr_players].casting_spell_idx == ToIndex(ESpell::SpellOfReturn))
    {
        return;
    }
    if(_FORTRESSES[itr_players].active == ST_FALSE)
    {
        return;
    }
    if(itr_players == HUMAN_PLAYER_IDX)
    {
        player_fame = OldGameBridge::GetFame(itr_players);
        offer_chance_pct = (2 + (player_fame / 25));
        if(_players[itr_players].famous > 0)
        {
            offer_chance_pct = (offer_chance_pct * 2);
        }
        SETMAX(offer_chance_pct, 10);
#ifdef STU_DEBUG  /* CLAUDE: debug trigger, compiled out of Release */
        /* HACK: */ if(DBG_trigger_offer_item == ST_TRUE)
        {
            offer_chance_pct = 100;
            _players[HUMAN_PLAYER_IDX].gold_reserve = 9999;
            DBG_trigger_offer_item = ST_FALSE;
        }
#endif
        if(Random(100) <= offer_chance_pct)
        {
            OfferItem(itr_players);
        }
    }

    if(_units >= 947)
    {
        return;
    }
    /* OGBUG  player_fame is only set in the human branch above; AI players get the human's fame for the mercenary and hero offer chances */
    offer_chance_pct = (1 + (player_fame / 20));
    if(_players[itr_players].famous > 0)
    {
        offer_chance_pct *= 2;
    }
    SETMAX(offer_chance_pct, 10);
    if(!Is_Person(itr_players))
    {
        offer_chance_pct += 10;
    }
#ifdef STU_DEBUG  /* CLAUDE: debug trigger, compiled out of Release */
    /* HACK: */ if(DBG_trigger_offer_merc == ST_TRUE)
    {
        offer_chance_pct = 100;
        _players[HUMAN_PLAYER_IDX].gold_reserve = 9999;
        DBG_trigger_offer_merc = ST_FALSE;
    }
#endif
    if(Random(100) <= offer_chance_pct)
    {
        OfferMercenaries(itr_players);
    }

    offer_chance_pct = (3 + (player_fame / 25));
    if(_players[itr_players].famous > 0)
    {
        offer_chance_pct *= 2;
    }
    SETMAX(offer_chance_pct, 10);
    if(!Is_Person(itr_players))
    {
        offer_chance_pct += 10;
    }
    offer_chance_pct = (offer_chance_pct / (((Player_Hero_Count(itr_players) + 1) / 2) + 1));
#ifdef STU_DEBUG  /* CLAUDE: debug trigger, compiled out of Release */
    /* HACK*/ if(DBG_trigger_offer_hero == ST_TRUE)
    {
        offer_chance_pct = 100;
        _players[HUMAN_PLAYER_IDX].gold_reserve = 9999;
        DBG_trigger_offer_hero = ST_FALSE;
    }
#endif
    if(
        (Random(100) <= offer_chance_pct)
        &&
        ((_units + 1) < MAX_UNIT_COUNT)
    )
    {
        OfferHero(itr_players);
    }
}


void Determine_Offer_For(int16_t itr_players)
{
    int16_t player_fame = 0;
    Determine_Offer_For(itr_players, player_fame);
}


void Determine_Offer(void)
{
    int16_t itr_players = 0;
    int16_t player_fame = Gets_Report_Later(0) ? static_cast<int16_t>(OldGameBridge::GetFame(0)) : 0;
    for(itr_players = 0; itr_players < _num_players; itr_players++)
    {
        if(!Gets_Report_Later(itr_players))
        {
            Determine_Offer_For(itr_players, player_fame);
        }
    }
}


// WZD o140p20
/**
 * @brief Resolves completed research and selects next research targets per player.
 *
 * @details
 * Runs once per turn to process research completion state for all active
 * players. For each player, the routine:
 *
 * 1. Optionally applies a debug shortcut that forces immediate human research
 *    completion by zeroing @c research_cost_remaining.
 * 2. Detects completed research
 *    (@c research_cost_remaining == 0 and valid @c researching_spell_idx) and
 *    grants the spell through @c Player_Gets_Spell().
 * 3. When reselection is required (negative research marker or no active spell
 *    during early setup turns), chooses a new research spell:
 *    - Human: opens the research selection UI.
 *    - AI: invokes AI research selection.
 * 4. Initializes @c research_cost_remaining for the newly selected spell,
 *    using @c som_research_cost for Spell of Mastery and the spell-table
 *    research cost otherwise.
 *
 * @return This function returns no value.
 *
 * @note @c did_learn_spell_anim tracks whether a learn-spell animation path ran
 *       and gates music restore after human reselection.
 * @note Mouse cursor list is switched to default/hourglass around the human
 *       research-selection dialog.
 * @note This function mutates per-player research fields including
 *       @c researching_spell_idx and @c research_cost_remaining.
 *
 * @see Player_Gets_Spell(), Spell_Research_Select(),
 *      AI_Spell_Research_Select(), Players_Apply_Magic_Power()
 */
// Learns what is finished, and chooses the next spell.
void Check_Spell_Research(int16_t itr_players)
{
    int16_t did_learn_spell_anim = ST_FALSE;

#ifdef STU_DEBUG
    if(DBG_trigger_research == ST_TRUE)
    {
        _players[itr_players].research_cost_remaining = 0;
        DBG_trigger_research = ST_FALSE;
    }
#endif
    if(
        (_players[itr_players].research_cost_remaining == 0)
        &&
        (_players[itr_players].researching_spell_idx > ToIndex(ESpell::None))
    )
    {
        Player_Gets_Spell(itr_players, _players[itr_players].researching_spell_idx, 1);  // learned from research
        did_learn_spell_anim = ST_TRUE;
    }
    if(
        (_players[itr_players].researching_spell_idx < ToIndex(ESpell::None))
        ||
        (
            (_players[itr_players].researching_spell_idx == ToIndex(ESpell::None))
            &&
            (_turn < 2)
        )
    )
    {
        if(itr_players == HUMAN_PLAYER_IDX)
        {
            Set_Mouse_List(1, mouse_list_default);
            Spell_Research_Select();
            Set_Mouse_List(1, mouse_list_hourglass);
            if(did_learn_spell_anim == ST_TRUE)
            {
                Stop_All_Sounds__STUB();
                Play_Background_Music();
            }
        }
        else
        {
            AI_Spell_Research_Select(itr_players);
        }
        if(_players[itr_players].researching_spell_idx == ToIndex(ESpell::SpellOfMastery))
        {
            _players[itr_players].research_cost_remaining = _players[itr_players].som_research_cost;
        }
        else
        {
            _players[itr_players].research_cost_remaining = spell_data_table[_players[itr_players].researching_spell_idx].research_cost;
        }
    }
}


void Players_Check_Spell_Research(void)
{
    int16_t itr_players = 0;
#ifdef STU_DEBUG  /* CLAUDE: debug trigger, compiled out of Release */
    if(DBG_trigger_complete_research_spell == ST_TRUE)
    {
        _players[HUMAN_PLAYER_IDX].research_cost_remaining = 0;
        DBG_trigger_complete_research_spell = ST_FALSE;
    }
#endif
    for(itr_players = 0; itr_players < _num_players; itr_players++)
    {
        if(!Gets_Report_Later(itr_players))
        {
            Check_Spell_Research(itr_players);
        }
    }
}


// WZD o140p21
// MoO2  Module: COLCALC  Player_Gets_Tech_App_()
/**
 * @brief Grants a spell to a player and updates research state/UI follow-up.
 *
 * @details
 * Marks @p spell_idx as known in the player's spell list and reconciles
 * research bookkeeping for both direct research completion and non-research
 * acquisition paths (trade, treasure, conquest, or scripted grants).
 *
 * High-level behavior:
 * 1. Applies Spell of Mastery progress carry-over adjustment by reducing
 *    @c som_research_cost using half the granted spell's research cost.
 * 2. Maps @p spell_idx into realm-local index space and writes
 *    @c sls_Known in @c spells_list.
 * 3. If the granted spell was the current research target:
 *    - Removes the spell from @c research_spells.
 *    - Rebuilds available research options.
 *    - Zeros @c research_cost_remaining.
 *    - Sets @c researching_spell_idx to @c ESpell::None if no choices remain,
 *      otherwise stores the negated spell id as the legacy "needs new pick"
 *      marker.
 * 4. If the spell was not the active research target:
 *    - Removes matching entry from @c research_spells (if present) and
 *      refreshes research options.
 * 5. Handles post-grant UX/AI flow:
 *    - Human + @p New_Research true: play learn animation and restore music
 *      when appropriate.
 *    - AI + completed research target: choose next research and initialize
 *      new remaining cost.
 *
 * @param player_idx Index of the player receiving the spell.
 * @param spell_idx Spell identifier being granted.
 * @param New_Research Nonzero when the spell was newly obtained through
 *                     research completion (drives animation/UX path).
 *
 * @return This function returns no value.
 *
 * @note Mutates multiple player research fields, including
 *       @c som_research_cost, @c spells_list, @c research_spells,
 *       @c research_cost_remaining, and @c researching_spell_idx.
 * @note Preserves legacy behavior where a negative
 *       @c researching_spell_idx indicates pending reselection.
 * @note The function assumes @p spell_idx is a valid spell-table index.
 *
 * @see Player_Research_Spells(), Learn_Spell_Animation(),
 *      AI_Spell_Research_Select(), Players_Check_Spell_Research()
 */
void Player_Gets_Spell(int16_t player_idx, int16_t spell_idx, int16_t New_Research)
{
    int16_t spells_cnt = 0;
    int16_t was_research_target = 0;
    int16_t spell_realm_idx = 0;
    int16_t spell_realm = 0;
    int16_t itr = 0;
    was_research_target = ST_FALSE;
    if(_players[player_idx].som_research_cost > (spell_data_table[spell_idx].research_cost / 2))
    {
        _players[player_idx].som_research_cost -= (spell_data_table[spell_idx].research_cost / 2);
    }
    else
    {
        _players[player_idx].som_research_cost = 0;
    }
    spell_realm = ((spell_idx - 1) / NUM_SPELLS_PER_MAGIC_REALM);
    spell_realm_idx = ((spell_idx - 1) % NUM_SPELLS_PER_MAGIC_REALM);
    _players[player_idx].spells_list[((spell_realm * NUM_SPELLS_PER_MAGIC_REALM) + spell_realm_idx)] = sls_Known;
    /* Check if this spell was the one currently being researched */
    if(_players[player_idx].researching_spell_idx == spell_idx)
    {
        was_research_target = ST_TRUE;
        for(itr = 0; itr < NUM_RESEARCH_SPELLS; itr++)
        {
            if(_players[player_idx].research_spells[itr] == _players[player_idx].researching_spell_idx)
            {
                Clear_Structure(itr, (uint8_t *)&_players[player_idx].research_spells[0], sizeof(_players[player_idx].research_spells[0]), NUM_RESEARCH_SPELLS);
                _players[player_idx].research_spells[(NUM_RESEARCH_SPELLS - 1)] = 0;
            }
        }
        spells_cnt = Player_Research_Spells(player_idx);
        _players[player_idx].research_cost_remaining = 0;
        if(spells_cnt == 0)
        {
            _players[player_idx].researching_spell_idx = ToIndex(ESpell::None);
        }
        else
        {
            /* OGBUG  -researching_spell_idx is the 'choose new research' marker; only a caller passing New_Research ST_TRUE shows the prompt, so after Conquest_Spells (New_Research 0) the negative value stays and Magic_Screen_Draw prints spell_data_table[negative].name */
            _players[player_idx].researching_spell_idx = -(_players[player_idx].researching_spell_idx);
        }
    }
    else
    {
        /* Spell was learned via other means (e.g. event, treasure, trade) */
        for(itr = 0; itr < NUM_RESEARCH_SPELLS; itr++)
        {
            if(_players[player_idx].research_spells[itr] == spell_idx)
            {
                Clear_Structure(itr, (uint8_t *)&_players[player_idx].research_spells[0], sizeof(_players[player_idx].research_spells[0]), NUM_RESEARCH_SPELLS);
                _players[player_idx].research_spells[(NUM_RESEARCH_SPELLS - 1)] = ToIndex(ESpell::None);
                Player_Research_Spells(player_idx);
            }
        }
    }
    if(
        (player_idx == HUMAN_PLAYER_IDX)
        &&
        (New_Research == ST_TRUE)
    )
    {
        Learn_Spell_Animation(spell_idx, was_research_target);
        if(was_research_target == ST_FALSE)
        {
            Stop_All_Sounds__STUB();
            Play_Background_Music();
        }
    }
    else if(
        (was_research_target == ST_TRUE)
        &&
        (player_idx != HUMAN_PLAYER_IDX)
    )
    {
        AI_Spell_Research_Select(player_idx);
        if(_players[player_idx].researching_spell_idx == ToIndex(ESpell::SpellOfMastery))
        {
            _players[player_idx].research_cost_remaining = _players[player_idx].som_research_cost;
        }
        else
        {
            _players[player_idx].research_cost_remaining = spell_data_table[_players[player_idx].researching_spell_idx].research_cost;
        }
    }
}


// WZD o140p24
// MoO2  Module: DIPLOMAC  Diplomacy_Growth_()
/**
 * @brief Applies per-turn diplomacy and side effects for active global enchantments.
 *
 * @details
 * Iterates all active players and processes persistent overland-enchantment
 * effects that influence diplomatic relations and global world state.
 *
 * Per-player processing includes:
 * - Resetting casting bookkeeping when no spell is currently being cast.
 * - Applying relation drift via @c Change_Relations_For_Enchantments() for
 *   each active global enchantment flag in @c _players[itr_players].Globals.
 * - Executing side-effect handlers for specific globals before relation
 *   adjustment:
 *   - @c EOverlandEnchantment::GreatWasting -> @c Apply_Great_Wasting()
 *   - @c EOverlandEnchantment::MeteorStorms -> @c Apply_Meteor_Storm()
 *   - @c EOverlandEnchantment::Armageddon -> @c Apply_Armageddon()
 *
 * Relation-change calls use per-enchantment divisors matching legacy behavior
 * (commonly @c 10, with @c ESpell::SpellOfMastery using @c 2).
 *
 * @return This function returns no value.
 *
 * @note The routine mutates global diplomacy state and may mutate terrain/city/
 *       unit state indirectly through world-effect spell handlers.
 * @note Processing is skipped for player slots beyond @c _num_players.
 * @note This function is part of the end-of-turn pipeline and is invoked from
 *       @c Next_Turn_Calc().
 *
 * @see Next_Turn_Calc(), Change_Relations_For_Enchantments(),
 *      Apply_Great_Wasting(), Apply_Meteor_Storm(), Apply_Armageddon()
 */
void Diplomacy_Growth_For_Enchantments(void)
{
    int16_t itr_players = 0;
    for(itr_players = 0; itr_players < _num_players; itr_players++)
    {
        const FSeatGuard Seat(itr_players);
        if(_players[itr_players].casting_spell_idx == ToIndex(ESpell::None))
        {
            _players[itr_players].casting_cost_original = 0;
        }
        if(_players[itr_players].casting_spell_idx == ToIndex(ESpell::SpellOfMastery))
        {
            Change_Relations_For_Enchantments(itr_players, ToIndex(ESpell::SpellOfMastery), 2);
        }
        if(_players[itr_players].Globals[ToIndex(EOverlandEnchantment::EternalNight)] > 0)
        {
            Change_Relations_For_Enchantments(itr_players, ToIndex(ESpell::EternalNight), 10);
        }
        if(_players[itr_players].Globals[ToIndex(EOverlandEnchantment::EvilOmens)] > 0)
        {
            Change_Relations_For_Enchantments(itr_players, ToIndex(ESpell::EvilOmens), 10);
        }
        if(_players[itr_players].Globals[ToIndex(EOverlandEnchantment::ZombieMastery)] > 0)
        {
            Change_Relations_For_Enchantments(itr_players, ToIndex(ESpell::ZombieMastery), 10);
        }
        if(_players[itr_players].Globals[ToIndex(EOverlandEnchantment::AuraOfMajesty)] > 0)
        {
            Change_Relations_For_Enchantments(itr_players, ToIndex(ESpell::AuraOfMajesty), 10);
        }
        if(_players[itr_players].Globals[ToIndex(EOverlandEnchantment::WindMastery)] > 0)
        {
            Change_Relations_For_Enchantments(itr_players, ToIndex(ESpell::WindMastery), 10);
        }
        if(_players[itr_players].Globals[ToIndex(EOverlandEnchantment::SuppressMagic)] > 0)
        {
            Change_Relations_For_Enchantments(itr_players, ToIndex(ESpell::SuppressMagic), 10);
        }
        if(_players[itr_players].Globals[ToIndex(EOverlandEnchantment::TimeStop)] > 0)
        {
            Change_Relations_For_Enchantments(itr_players, ToIndex(ESpell::TimeStop), 10);
        }
        if(_players[itr_players].Globals[ToIndex(EOverlandEnchantment::NaturesAwareness)] > 0)
        {
            Change_Relations_For_Enchantments(itr_players, ToIndex(ESpell::NaturesAwareness), 10);
        }
        if(_players[itr_players].Globals[ToIndex(EOverlandEnchantment::NaturesWrath)] > 0)
        {
            Change_Relations_For_Enchantments(itr_players, ToIndex(ESpell::NaturesWrath), 10);
        }
        if(_players[itr_players].Globals[ToIndex(EOverlandEnchantment::HerbMastery)] > 0)
        {
            Change_Relations_For_Enchantments(itr_players, ToIndex(ESpell::HerbMastery), 10);
        }
        if(_players[itr_players].Globals[ToIndex(EOverlandEnchantment::ChaosSurge)] > 0)
        {
            Change_Relations_For_Enchantments(itr_players, ToIndex(ESpell::ChaosSurge), 10);
        }
        if(_players[itr_players].Globals[ToIndex(EOverlandEnchantment::DoomMastery)] > 0)
        {
            Change_Relations_For_Enchantments(itr_players, ToIndex(ESpell::DoomMastery), 10);
        }

        if(_players[itr_players].Globals[ToIndex(EOverlandEnchantment::GreatWasting)] > 0)
        {
            Apply_Great_Wasting(itr_players);
            Change_Relations_For_Enchantments(itr_players, ToIndex(ESpell::GreatWasting), 10);
        }
        if(_players[itr_players].Globals[ToIndex(EOverlandEnchantment::MeteorStorms)] > 0)
        {
            Apply_Meteor_Storm(itr_players);
            Change_Relations_For_Enchantments(itr_players, ToIndex(ESpell::MeteorStorms), 10);
        }
        if(_players[itr_players].Globals[ToIndex(EOverlandEnchantment::Armageddon)] > 0)
        {
            Apply_Armageddon(itr_players);
            Change_Relations_For_Enchantments(itr_players, ToIndex(ESpell::Armageddon), 10);
        }

        if(_players[itr_players].Globals[ToIndex(EOverlandEnchantment::Tranquility)] > 0)
        {
            Change_Relations_For_Enchantments(itr_players, ToIndex(ESpell::Tranquility), 10);
        }
        if(_players[itr_players].Globals[ToIndex(EOverlandEnchantment::LifeForce)] > 0)
        {
            Change_Relations_For_Enchantments(itr_players, ToIndex(ESpell::LifeForce), 10);
        }
        if(_players[itr_players].Globals[ToIndex(EOverlandEnchantment::Crusade)] > 0)
        {
            Change_Relations_For_Enchantments(itr_players, ToIndex(ESpell::Crusade), 10);
        }
        if(_players[itr_players].Globals[ToIndex(EOverlandEnchantment::JustCause)] > 0)
        {
            Change_Relations_For_Enchantments(itr_players, ToIndex(ESpell::JustCause), 10);
        }
        if(_players[itr_players].Globals[ToIndex(EOverlandEnchantment::HolyArms)] > 0)
        {
            Change_Relations_For_Enchantments(itr_players, ToIndex(ESpell::HolyArms), 10);
        }
    }
}


// WZD o140p26
/**
 * @brief Randomly converts existing volcano squares back into mountains.
 *
 * @details
 * Scans every map square on every plane, identifies squares whose terrain type
 * is currently @c tt_Volcano, and gives each such square an independent 3%
 * chance to cool off during this turn. When the roll succeeds, the square is
 * converted to a mountain via @c Set_Terrain_Type_Mountain().
 *
 * After the full-world pass completes, the function refreshes volcano-related
 * bookkeeping by calling @c Volcano_Counts().
 *
 * @return This function returns no value.
 *
 * @note Terrain classification is derived from
 *       @c p_world_map[plane][y][x] % NUM_TERRAIN_TYPES.
 * @note The cooling check is stochastic and performed once per volcano square
 *       per end-of-turn invocation.
 * @note This function affects both Arcanus and Myrror by iterating
 *       @c NUM_PLANES.
 *
 * @see Next_Turn_Calc(), Set_Terrain_Type_Mountain(), Volcano_Counts()
 */
void Cool_Off_Volcanoes(void)
{
    int16_t terrain_type = 0;
    int16_t itr_wp = 0;
    int16_t itr_wy = 0;
    int16_t itr_wx = 0;
    for(itr_wp = 0; itr_wp < NUM_PLANES; itr_wp++)
    {
        for(itr_wx = 0; itr_wx < WORLD_WIDTH; itr_wx++)
        {
            for(itr_wy = 0; itr_wy < WORLD_HEIGHT; itr_wy++)
            {
                terrain_type = (p_world_map[itr_wp][itr_wy][itr_wx] % NUM_TERRAIN_TYPES);
                if(terrain_type == tt_Volcano)
                {
                    if(Random(100) < 3)
                    {
                        Set_Terrain_Type_Mountain(itr_wx, itr_wy, itr_wp);
                    }
                }
            }
        }
    }
    Volcano_Counts();
}


// WZD o140p27
// drake178: AI_CullTheWeak()
/*
; after turn 99, disbands any non-garrison AI unit that
; costs less than its wizard's average, and every 25
; turns, recalculates the average and disbands up to
; one such unit from each garrison too
*/
/*

IDGI  uses GUI_Multipurpose_Int to track count of culled military units, for the every turn culling

¿ units_in_city is {F,T} of whether each _units[] is in a city that is not owned by the neutral or human player ?
...to what end?

*/
void AI_Kill_Lame_Units(void)
{
    int16_t troops[MAX_STACK] = { 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    int16_t did_remove_unit = 0;
    int16_t troop_count = 0;
    int16_t * units_in_city = 0;
    int16_t unit_owner = 0;
    int16_t unit_type = 0;
    int16_t itr_units = 0;  // _SI_
    int16_t itr_cities = 0;  // _SI_
    int16_t itr_troops = 0;  // _DI_

    if(_turn < 100)
    {
        return;
    }

    units_in_city = (int16_t *)Near_Allocate_First(_units);

    for(itr_units = 0; itr_units < _units; itr_units++)
    {

        units_in_city[itr_units] = ST_FALSE;

    }

    if((_turn % 25) != 0)
    {

        for(itr_cities = 0; itr_cities < _cities; itr_cities++)
        {

            if(
                (_CITIES[itr_cities].owner_idx == NEUTRAL_PLAYER_IDX)
                ||
                (_CITIES[itr_cities].owner_idx == HUMAN_PLAYER_IDX)
            )
            {
                continue;
            }

            Army_At_City(itr_cities, &troop_count, &troops[0]);

            for(itr_troops = 0; itr_troops < troop_count; itr_troops++)
            {

                units_in_city[troops[itr_troops]] = ST_TRUE;

            }

        }

    }
    else
    {

        AI_Calculate_Average_Unit_Cost();

        for(itr_cities = 0; itr_cities < _cities; itr_cities++)
        {

            if(
                (_CITIES[itr_cities].owner_idx == NEUTRAL_PLAYER_IDX)
                ||
                (_CITIES[itr_cities].owner_idx == HUMAN_PLAYER_IDX)
            )
            {
                continue;
            }

            Army_At_City(itr_cities, &troop_count, &troops[0]);

            for(itr_troops = 0; itr_troops < troop_count; itr_troops++)
            {

                units_in_city[troops[itr_troops]] = ST_TRUE;

            }

            did_remove_unit = ST_FALSE;

            for(itr_troops = 0; itr_troops < troop_count; itr_troops++)
            {

                if(did_remove_unit == ST_FALSE)
                {

                    if(_unit_type_table[_UNITS[troops[itr_troops]].type].cost < (_players[_CITIES[itr_cities].owner_idx].average_unit_cost / 2))
                    {

                        OldGameBridge::KillUnit(troops[itr_troops], EUnitLoss::Killed);

                        did_remove_unit = ST_TRUE;

                    }

                }

            }

        }

    }


    // ¿ does this subsequently get used in  AI_Next_Turn() ?
    // count of killed military units? doesn't inlude units killed in cities...
    GUI_Multipurpose_Int = 0;

    for(itr_units = 0; itr_units < _units; itr_units++)
    {

        unit_owner = _UNITS[itr_units].owner_idx;

        unit_type = _UNITS[itr_units].type;

        if(
            (!Is_Person(unit_owner))
            &&
            (unit_owner < NEUTRAL_PLAYER_IDX)
        )
        {

            if(
                ((_unit_type_table[unit_type].Abilities & UA_CREATEOUTPOST) == 0)
                &&
                ((_unit_type_table[unit_type].Abilities & UA_MELD) == 0)
                &&
                (_unit_type_table[unit_type].Construction == 0)
                &&
                (_unit_type_table[unit_type].Transport == 0)
                &&
                (unit_type > ToIndex(EUnitType::Trireme))  /* ¿ BUGBUG  `>=` || EUnitType::HeroChosen (34) || 'Last Hero Unit Index' ? */
                &&
                (_unit_type_table[unit_type].cost < (_players[unit_owner].average_unit_cost / 2))
                &&
                (units_in_city[itr_units] == ST_FALSE)
            )
            {

                OldGameBridge::KillUnit(itr_units, EUnitLoss::Killed);

                GUI_Multipurpose_Int++;

            }

        }

    }

}


// WZD o140p28
// drake178: AI_GetAvgUnitCosts()
// ¿ MoO2  Module: AIBUILD  Mean_Ship_Strength_() ?
/*
; calculates and sets into the wizard record the
; average combat unit value (total cost / count) of
; each AI wizard
*/
/*

only for 'Computer Player', not 'Human Player' or 'Neutral Player'
does not include Settler; Magic Spirit, Guardian Spirit; Engineer, Trireme, Galley, Catapult, Warship;
OON XREF:  AI_Kill_Lame_Units()

*/
void AI_Calculate_Average_Unit_Cost(void)
{
    int16_t unit_counts[NUM_PLAYERS] = { 0, 0, 0, 0, 0, 0 };
    int32_t unit_costs[NUM_PLAYERS] = { 0, 0, 0, 0, 0, 0 };
    int16_t unit_owner = 0;
    // int16_t itr_players__units = 0;  // _SI_
    int16_t itr_players = 0;  // _SI_
    int16_t itr_units = 0;  // _SI_
    int16_t unit_type = 0;  // _DI_

    for(itr_players = 0; itr_players < NUM_PLAYERS; itr_players++)
    {

        unit_costs[itr_players] = 0;

        unit_counts[itr_players] = 0;

    }

    for(itr_units = 0; itr_units < _units; itr_units++)
    {

        unit_owner = _UNITS[itr_units].owner_idx;

        unit_type = _UNITS[itr_units].type;

        if(
            (!Is_Person(unit_owner))
            &&
            (unit_owner < NEUTRAL_PLAYER_IDX)
        )
        {

            // NOT Settler; Magic Spirit, Guardian Spirit; Engineer, Trireme, Galley, Catapult, Warship;
            if(
                ((_unit_type_table[unit_type].Abilities & UA_CREATEOUTPOST) == 0)
                &&
                ((_unit_type_table[unit_type].Abilities & UA_MELD) == 0)
                &&
                (_unit_type_table[unit_type].Construction == 0)
                &&
                (_unit_type_table[unit_type].Transport == 0)
            )
            {

                unit_costs[unit_owner] += _unit_type_table[unit_type].cost;

                unit_counts[unit_owner]++;

            }

        }

    }

    for(itr_players = 1; itr_players < NUM_PLAYERS; itr_players++)
    {

        if(unit_counts[itr_players] != 0)
        {

            _players[itr_players].average_unit_cost = (unit_costs[itr_players] / unit_counts[itr_players]);

        }

    }

}



/*
    WIZARDS.EXE  ovr140
*/

// WZD o141p01
// drake178:  GAME_AutoSave()
// MoO2  Module: NEXTTURN  Do_Autosave_()
/*
; if the current turn is divisible by 4, saves the game
; into slot index 8 (SAVE9.GAM), the "continue" save
; that can not be loaded from the save/load screen, but
; is started automatically by wizards.exe
*/
void Do_Autosave(void)
{
    struct s_mouse_list mouse_list[1] = { 0, 0, 0, 0, 0, 0 };
    if((_turn % 4) != 0) { return; }
    mouse_list[0].image_num = crsr_Hourglass;
    mouse_list[0].center_offset = 0;
    mouse_list[0].x1 = SCREEN_XMIN;
    mouse_list[0].y1 = SCREEN_YMIN;
    mouse_list[0].x2 = SCREEN_XMAX;
    mouse_list[0].y2 = SCREEN_YMAX;
    Set_Mouse_List(1, mouse_list);
    Save_SAVE_GAM(8);
    Save_People(8);
    Set_Mouse_List(1, mouse_list_default);
    IDK_autosave = ST_FALSE;
}


// DNE in MoM
// MoO2  Module: NEXTTURN  Get_Winner_()
/*
e.g., `magic_master_idx = Get_Winner();`
*/
int16_t Get_Winner(void)
{
    int16_t winner_idx = 0;
    // int16_t player_idx = 0;  /* CLAUDE: only the commented-out fortress scan below used it */
    winner_idx = ST_UNDEFINED;
    if(m_magic_winner_idx != ST_UNDEFINED)
    {
        winner_idx = m_magic_winner_idx;
    }
    else
    {
        // if((N_Living_Human_Players() == 0) || (N_Living_Players() == 1))  /* Human Player is Dead or Alone */
        // {
        //     for(player_idx = 0; player_idx < _num_players; player_idx++)
        //     {
        //         if(_FORTRESSES[player_idx].active)
        //         {
        //             winner_idx = player_idx;
        //         }
        //     }
        // }
        /* CLAUDE: the recorded conquest end, not an inference from fortress flags -- see g_conquest_winner_idx */
        winner_idx = g_conquest_winner_idx;
    }
    return winner_idx;
}


// DNE in MoM
// MoO2  COLCALC  N_Living_Players_()
int16_t N_Living_Players(void)
{
    int16_t n_living_players = 0;
    int16_t player_idx = 0;
    for(player_idx = 0; player_idx < _num_players; player_idx++)
    {
        if(_FORTRESSES[player_idx].active)
        {
            n_living_players++;
        }
    }
    return n_living_players;
}


// DNE in MoM
// MoO2  COLCALC  N_Living_Human_Players_()
int16_t N_Living_Human_Players(void)
{
    int16_t n_living_human_players = 0;
    int16_t player_idx = 0;
    for(player_idx = 0; player_idx < _num_players; player_idx++)
    {
        if(_FORTRESSES[player_idx].active)
        {
            if(player_idx == HUMAN_PLAYER_IDX)
            {
                n_living_human_players++;
            }
        }
    }
    return n_living_human_players;
}
