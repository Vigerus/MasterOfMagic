/*
    Unit List Window

    WIZARDS.EXE
        ovr079
*/

#include <algorithm>
#include <array>
#include <string>
#include <vector>

#include "STU_GARB.h"  /* CLAUDE */  /* Stack_Garbage() */
#include "GENDRAW.h"  /* Draw_Expanding_Box(); Redraw_Expanding_Box_Lines() */
#include "Allocate.h"
#include "FLIC_Draw.h"
#include "Fields.h"
#include "Fonts.h"
#include "Graphics.h"
#include "Help.h"
#include "MOX_DAT.h"  /* _screen_seg */
#include "MOX_DEF.h"
#include "MOX_T4.h"
#include "MOX_TYPE.h"
#include "VideoPages.h"
#include "Timer.h"

#include "Combat.h"
#include "COMBINIT.h"   /* Load_Battle_Unit */
#include "LOADER.h"
#include "UNITTYPE.h"
#include "UnitMove.h"
#include "UnitStat.h"
#include "MainScr.h"

#include "stu_compat.h"

#include <string.h>

#include "UnitList.h"
#include "OldGameBridge.h"
#include "UnitMemory.h"



// dseg:BFF2                                                 ¿ BEGIN:  ovr056  Production Screen ?
// ...
// WZD dseg:C00E 00 00                                           m_ulw_window_field dw 0                         ; DATA XREF: IDK_ULW_Add_Fields+20vw ...
// WZD dseg:C010 00 00                                           m_ulw_full_screen_ESC_field dw 0               ; DATA XREF: Unit_List_Window+272vr ...

int16_t _ulw_window_field;
int16_t _ulw_full_screen_ESC_field;



// WZD dseg:49E6                                                 BEGIN:  ovr079 - Initialized Data  (Unit List Window)

// WZD dseg:49E6 58                                              
char str_hotkey_X__ovr079[] = "X";

// WZD dseg:49E7 00                                              
char str_emptystring__ovr079[] = "";

// WZD dseg:49E8
char str_RampagingMonsters[] = "Rampaging Monsters";

// WZD dseg:49FB
char str_Raiders[] = "Raiders";

// WZD dseg:4A03
char str_Units[] = " Units";

// WZD dseg:4A0A
char str_hotkey_ESC__ovr079[] = "\x1B";

// WZD dseg:4A0A                                                 END:  ovr079 - Initialized Data  (Unit List Window)



// WZD dseg:C2C0                                                 BEGIN:  ovr079 - Uninitialized Data  (Unit List Window)

// WZD dseg:C2C0
int16_t m_ulw_height;

// WZD dseg:C2C2
int16_t m_ulw_unit_owner_idx;

// WZD dseg:C2C4 00 00                                           dw 0

// WZD dseg:C2C6
int16_t m_ulw_troop_count;

// WZD dseg:C2C8
int16_t * ULW_stack_fields;

// WZD dseg:C2CA
int16_t * m_ulw_troops;

// WZD dseg:C2CC
int16_t m_ulw_unit_idx;

// WZD dseg:C2CE
int16_t ULW_IDK_dim2;

// WZD dseg:C2D0
int16_t ULW_IDK_dim1;

// WZD dseg:C2D2
int16_t m_ulw_start_y;

// WZD dseg:C2D4
int16_t m_ulw_start_x;

// WZD dseg:C2D6 00 00                                           dw 0

// WZD dseg:C2D6                                                 END:  ovr079 - Uninitialized Data  (Unit List Window)



/*
    WIZARDS.EXE  ovr079
*/

// WZD o79p01
/*
x,y only used for the expanding box/grow-out effect

Main_Screen()
    #### Section 9.2.2.2      Right-Click Movement Map - Stack - Other
    target_world_x = (_main_map_grid_x * SQUARE_WIDTH);
    target_world_y = (_main_map_grid_y * SQUARE_HEIGHT);
    |-> Unit_List_Window(unit_idx, 0, target_world_x, target_world_y)

IDK_Spell_Casting_Screen()
    |-> Unit_List_Window(_SI_, 1, LeftX@, TopY@)

*/
int16_t Unit_List_Window(int16_t unit_idx, int16_t flag, int16_t x, int16_t y)
{
    int16_t hotkey_X;
    SAMB_ptr temp_screen_seg;
    int16_t selected_unit_idx;
    int16_t screen_changed;
    int16_t scanned_field;
    int16_t input_field_idx;
    int16_t itr_units;  // _SI_
    int16_t itr_troops;  // _SI_
    int16_t leave_screen;  // _DI_

    Cache_Graphics_Unit_List_Window();

    Load_Palette_From_Animation(_unitlist_background_seg);
    Apply_Palette();

    Set_Page_Off();
    Copy_On_To_Off_Page();
    Copy_Off_To_Back();

    selected_unit_idx = ST_UNDEFINED;

    m_ulw_unit_idx = unit_idx;

    Set_Mouse_List(1, mouse_list_default);

    GUI_String_1 = (char *)Near_Allocate_First(100);
    GUI_String_2 = (char *)Near_Allocate_Next(100);

    m_ulw_troops = (int16_t *)Near_Allocate_Next(18);

    ULW_stack_fields = (int16_t *)Near_Allocate_Next(18);

    m_ulw_unit_owner_idx = _UNITS[m_ulw_unit_idx].owner_idx;

    m_ulw_troop_count = 0;


    for(itr_units = 0; ((itr_units < _units) && (m_ulw_troop_count < MAX_STACK)); itr_units++)
    {
        if(
            (_UNITS[itr_units].owner_idx == _UNITS[m_ulw_unit_idx].owner_idx)
            &&
            (
                (_UNITS[itr_units].wp == _UNITS[m_ulw_unit_idx].wp)
                ||
                (_UNITS[itr_units].in_tower == ST_TRUE)
            )
            &&
            (_UNITS[itr_units].wx == _UNITS[m_ulw_unit_idx].wx)
            &&
            (_UNITS[itr_units].wy == _UNITS[m_ulw_unit_idx].wy)
            &&
            (
                (m_ulw_unit_owner_idx == _current_player_idx)
                ||
                (Unit_Has_Invisibility(itr_units) != ST_TRUE)
            )
        )
        {
            m_ulw_troops[m_ulw_troop_count] = itr_units;
            m_ulw_troop_count++;
        }
    }


    /*
        x1 is always 45
        y1 is 76 for 1 unit     ... 24 + (1 * 19) = 24 + 19 = 43 ... 97 - (43 / 2) = 97 - 21 = 76
              57 for 3 units
              47 for 4 units
    */
    m_ulw_start_x = 45;
    m_ulw_start_y = 0;
    ULW_IDK_dim1 = 8;
    ULW_IDK_dim2 = 24;

    m_ulw_height = (ULW_IDK_dim2 + (m_ulw_troop_count * 19));

    m_ulw_start_y = (97 - (m_ulw_height / 2));

    m_ulw_height = (m_ulw_start_y + m_ulw_height);  // ~ y2 = y1 + h


    temp_screen_seg = Allocate_First_Block(_screen_seg, 1);

    Set_Page_Off();

    Unit_List_Window_Draw();

    // TODO  HLP_NoResizeExpand__TODO(m_ulw_start_x, m_ulw_start_y, (m_ulw_start_x + 238), (m_ulw_height + 5), x, y, (x + 19), (y + 16), 1);
    Draw_Expanding_Box(m_ulw_start_x, m_ulw_start_y, (m_ulw_start_x + 238), (m_ulw_height + 5), x, y, (x + 19), (y + 16), ST_TRUE);  /* CLAUDE */  /* asm: call j_HLP_NoResizeExpand__TODO - was a TODO comment */

    Deactivate_Auto_Function();

    Assign_Auto_Function(Unit_List_Window_Draw, 1);

    Set_Input_Delay(1);

    Deactivate_Help_List();

    GUI_SetFullHelp();  // DEDU  what does this accomplish?

    leave_screen = ST_FALSE;

    // screen_changed = ST_FALSE;  // DNE in Dasm
    /* OGBUG  screen_changed (bp-6) is read by the first pass of the loop before it is ever written: a nonzero leftover skips the first frame's redraw */
    /* HACK */  screen_changed = Stack_Garbage();  /* CLAUDE */  /* OG: uninitialised; only compared with e_ST_FALSE */

    while(leave_screen == ST_FALSE)
    {

        Mark_Time();

        Clear_Fields();

        Unit_List_Window_Add_Fields(flag);

        hotkey_X = Add_Hot_Key(str_hotkey_X__ovr079);

        input_field_idx = Get_Input();

        scanned_field = Scan_Input();

        if(input_field_idx == _ulw_full_screen_ESC_field)
        {
            leave_screen = ST_TRUE;
        }

        for(itr_troops = 0; itr_troops < m_ulw_troop_count; itr_troops++)
        {
            if(ULW_stack_fields[itr_troops] == input_field_idx)
            {
                selected_unit_idx = m_ulw_troops[itr_troops];
                leave_screen = ST_UNDEFINED;
            }
        }

        if((leave_screen == ST_FALSE) && (screen_changed == ST_FALSE) )
        {
            Copy_Back_To_Off();
            Unit_List_Window_Draw();
            PageFlip_FX();
            Release_Time(1);
        }
        screen_changed = ST_FALSE;
    }


    _page_flip_effect = 3;

    Deactivate_Auto_Function();
    Reset_Window();
    Clear_Fields();
    Deactivate_Help_List();
    Cache_Graphics_Overland();

    return selected_unit_idx;
}


static void Draw_Unit_List_Stats(int16_t stat_x, int16_t stat_y, const s_BATTLE_UNIT & battle_unit, int16_t move_flags)
{
    int16_t stats[5] = { 0, 0, 0, 0, 0 };
    int16_t attack_type_icon = 0;
    SAMB_ptr stat_icon_pict = NULL;
    int16_t itr_stats = 0;

    stats[0] = battle_unit.melee;


    if(
        (battle_unit.ranged_type != ST_UNDEFINED)
        &&
        (
            ((battle_unit.ranged_type / 10) == 1)
            ||
            ((battle_unit.ranged_type / 10) == 2)
            ||
            ((battle_unit.ranged_type / 10) == 3)
        )
    )
    {
        stats[1] = battle_unit.ranged;
    }
    else
    {
        stats[1] = 0;
    }

    stats[2] = battle_unit.defense;

    stats[3] = battle_unit.hits;

    stats[4] = (battle_unit.movement_points / 2);


    for(itr_stats = 0; itr_stats < 5; itr_stats++)
    {

        if(stats[itr_stats]  > 0)
        {
            Print_Integer_Right(stat_x, stat_y, stats[itr_stats]);

// TODO  _help_entries
// mov     ax, _SI_itr
// mov     dx, 5
// imul    dx
// add     ax, _DI_itr_stats
// mov     dx, 10
// imul    dx
// mov     dx, [bp+y]
// add     dx, -9
// mov     bx, ax
// mov     [_help_entries.help_00.x1+bx], dx
// mov     ax, _SI_itr
// mov     dx, 5
// imul    dx
// add     ax, _DI_itr_stats
// mov     dx, 10
// imul    dx
// mov     dx, [bp+x]
// add     dx, 0FFFEh
// mov     bx, ax
// mov     [_help_entries.help_00.y1+bx], dx
// mov     ax, _SI_itr
// mov     dx, 5
// imul    dx
// add     ax, _DI_itr_stats
// mov     dx, 10
// imul    dx
// mov     dx, [bp+y]
// add     dx, 9
// mov     bx, ax
// mov     [_help_entries.help_00.x2+bx], dx
// mov     ax, _SI_itr
// mov     dx, 5
// imul    dx
// add     ax, _DI_itr_stats
// mov     dx, 10
// imul    dx
// mov     dx, [bp+x]
// add     dx, 5
// mov     bx, ax
// mov     [_help_entries.help_00.y2+bx], dx

            switch(itr_stats)
            {
                case 0:
                {
                    // TODO  mov     [word ptr _help_entries.help_00.entry_idx+bx], HLP_MELEE
                    Melee_Type_Icon(battle_unit.Weapon_Plus1, &attack_type_icon);
                    stat_icon_pict = unitview_stat_icons_seg[attack_type_icon];
                } break;
                case 1:
                {
                    // TODO  mov     [word ptr _help_entries.help_00.entry_idx+bx], HLP_RANGE
                    Ranged_Type_Icon(battle_unit.ranged_type, &attack_type_icon);
                    stat_icon_pict = unitview_stat_icons_seg[attack_type_icon];
                } break;
                case 2:
                {
                    // TODO  mov     [word ptr _help_entries.help_00.entry_idx+bx], HLP_ARMOR
                    stat_icon_pict = unitview_stat_icons_seg[9];
                } break;
                case 3:
                {
                    // TODO  mov     [word ptr _help_entries.help_00.entry_idx+bx], HLP_HITS
                    stat_icon_pict = unitview_stat_icons_seg[10];
                } break;
                case 4:
                {
                    // TODO  mov     [word ptr _help_entries.help_00.entry_idx+bx], HLP_UNIT_MOVES
                    Moves_Type_Icon(move_flags, &attack_type_icon);
                    stat_icon_pict = unitview_stat_icons_seg[attack_type_icon];
                } break;
                // Error	C4703	potentially uninitialized local pointer variable 'stat_icon_pict' used	003_MoM	C:\STU\devel\ReMoM\MoM\src\UnitList.c	536		
                default:
                {
                    stat_icon_pict = NULL;
                }
                break;
            }

            Draw((stat_x + 1), (stat_y - 2), stat_icon_pict);

            Line((stat_x + 1), (stat_y - 1), (stat_x + 1), (stat_y + 5), 197);

            Line((stat_x + 1), (stat_y + 5), (stat_x + 9), (stat_y + 5), 246);


        }

        stat_x += 20;
    }
}


// The same window, for units that were seen earlier: their state now is not known.
static std::vector<FSeenUnit> shown_seen_units;


static void Seen_Units_Window_Draw()
{
    const int16_t owner_idx = static_cast<int16_t>(OldGameBridge::ToPlayerIndex(shown_seen_units[0].Owner));
    if(owner_idx == NEUTRAL_PLAYER_IDX)
    {
        _players[owner_idx].banner_id = NEUTRAL_PLAYER_BANNER_COLOR_IDX;
    }
    std::array<uint8_t, 6> colors;
    colors.fill(COL_Banners2[_players[owner_idx].banner_id]);
    Set_Font_Colors_15(4, colors.data());
    Set_Font_Style_Shadow_Down(4, 15, 0, 0);
    Set_Outline_Color(0);
    Set_Page_Off();
    Set_Window(SCREEN_XMIN, SCREEN_YMIN, SCREEN_XMAX, m_ulw_height);
    Clipped_Draw(m_ulw_start_x, m_ulw_start_y, _unitlist_background_seg);
    Reset_Window();
    Draw(m_ulw_start_x, m_ulw_height, _unitlist_bottom_seg);

    std::string title = std::string(_players[owner_idx].name) + str_Units;
    if(owner_idx == NEUTRAL_PLAYER_IDX)
    {
        const bool is_fantastic = (_unit_type_table[static_cast<size_t>(shown_seen_units[0].Type)].Abilities & UA_FANTASTIC) != 0;
        title = is_fantastic ? str_RampagingMonsters : str_Raiders;
    }
    Set_Font_Style_Outline(4, 15, 0, 0);
    Set_Outline_Color(252);
    Print_Centered((m_ulw_start_x + 118), (m_ulw_start_y + 7), title.data());

    const int16_t x_start = (m_ulw_start_x + ULW_IDK_dim1);
    int16_t y_start = (m_ulw_start_y + ULW_IDK_dim2);
    for(const FSeenUnit & Seen : shown_seen_units)
    {
        Draw(x_start, y_start, _unit_colored_backgrounds_seg[_players[owner_idx].banner_id]);
        Draw_Unit_Type_Figure(x_start, y_start, Seen.Type, owner_idx);

        colors = {197, 255, 80, 255, 0, 0};
        Set_Font_Colors_15(2, colors.data());
        Set_Font_Style_Outline(2, 15, 0, 0);
        Set_Outline_Color(251);
        std::string name = *_unit_type_table[static_cast<size_t>(Seen.Type)].name;
        Print((x_start + 24), (y_start + 1), name.data());

        std::string turn = "Seen in turn " + std::to_string(Seen.Turn);
        Set_Font_Style_Outline(0, 15, 0, 0);
        Print((x_start + 24), (y_start + 11), turn.data());

        colors = {250, 252, 0, 0, 0, 0};
        Set_Font_Colors_15(1, colors.data());
        Set_Font_Style(1, 15, 0, 0);
        Set_Outline_Color(252);
        // What everybody knows about such units, without experience and weapons
        const s_UNIT_TYPE & unit_type = _unit_type_table[static_cast<size_t>(Seen.Type)];
        s_BATTLE_UNIT basic_unit = {};
        basic_unit.melee = unit_type.Melee;
        basic_unit.ranged = unit_type.Ranged;
        basic_unit.ranged_type = unit_type.Ranged_Type;
        basic_unit.defense = unit_type.Defense;
        basic_unit.hits = unit_type.Hits;
        basic_unit.movement_points = unit_type.moves2_base;
        Draw_Unit_List_Stats((m_ulw_start_x + 140), (y_start + 7), basic_unit, static_cast<int16_t>(unit_type.Move_Flags));
        y_start += 19;
    }
}


void Seen_Units_Window(const std::vector<FSeenUnit> & seen_units, int16_t x, int16_t y)
{
    shown_seen_units = seen_units;
    shown_seen_units.resize(std::min(shown_seen_units.size(), static_cast<size_t>(MAX_STACK)));

    Cache_Graphics_Unit_List_Window();
    Load_Palette_From_Animation(_unitlist_background_seg);
    Apply_Palette();
    Set_Page_Off();
    Copy_On_To_Off_Page();
    Copy_Off_To_Back();
    Set_Mouse_List(1, mouse_list_default);
    ULW_stack_fields = (int16_t *)Near_Allocate_First(18);
    m_ulw_start_x = 45;
    ULW_IDK_dim1 = 8;
    ULW_IDK_dim2 = 24;
    const int16_t height = static_cast<int16_t>(ULW_IDK_dim2 + (static_cast<int16_t>(shown_seen_units.size()) * 19));
    m_ulw_start_y = (97 - (height / 2));
    m_ulw_height = (m_ulw_start_y + height);
    Allocate_First_Block(_screen_seg, 1);
    Seen_Units_Window_Draw();
    Draw_Expanding_Box(m_ulw_start_x, m_ulw_start_y, (m_ulw_start_x + 238), (m_ulw_height + 5), x, y, (x + 19), (y + 16), ST_TRUE);
    Deactivate_Auto_Function();
    Assign_Auto_Function(Seen_Units_Window_Draw, 1);
    Set_Input_Delay(1);
    int16_t input_field_idx = ST_UNDEFINED;
    do
    {
        Mark_Time();
        Copy_Back_To_Off();
        Seen_Units_Window_Draw();
        PageFlip_FX();
        Clear_Fields();
        Unit_List_Window_Add_Fields(ST_FALSE);
        input_field_idx = Get_Input();
        Release_Time(1);
    }
    while(input_field_idx != _ulw_full_screen_ESC_field);

    _page_flip_effect = pfe_Dissolve;
    Deactivate_Auto_Function();
    Reset_Window();
    Clear_Fields();
    Cache_Graphics_Overland();
}


// WZD o79p02
/*


UNITVIEW.LBX, 028  UNITLIST    unitlist backgrnd
UNITVIEW.LBX, 029  UNITLIST    unitlist bottom
_unitlist_background_seg = LBX_Reload_Next(unitview_lbx_file, 28, GFX_Swap_Seg);
_unitlist_bottom_seg = LBX_Reload_Next(unitview_lbx_file, 29, GFX_Swap_Seg);
*/
void Unit_List_Window_Draw(void)
{
    int16_t temp_unit_type = 0;
    int16_t stat_y = 0;
    int16_t stat_x = 0;
    uint8_t colors[6] = { 0, 0, 0, 0, 0, 0 };
    int16_t unit_type = 0;
    int16_t y_start = 0;
    int16_t x_start = 0;
    int16_t hero_unit_idx = 0;
    int16_t itr = 0;

    if(m_ulw_unit_owner_idx == NEUTRAL_PLAYER_IDX)
    {
        _players[m_ulw_unit_owner_idx].banner_id = NEUTRAL_PLAYER_BANNER_COLOR_IDX;
    }

    colors[0] = COL_Banners2[_players[m_ulw_unit_owner_idx].banner_id];
    colors[1] = COL_Banners2[_players[m_ulw_unit_owner_idx].banner_id];
    colors[2] = COL_Banners2[_players[m_ulw_unit_owner_idx].banner_id];
    colors[3] = COL_Banners2[_players[m_ulw_unit_owner_idx].banner_id];
    colors[4] = COL_Banners2[_players[m_ulw_unit_owner_idx].banner_id];
    colors[5] = COL_Banners2[_players[m_ulw_unit_owner_idx].banner_id];

    Set_Font_Colors_15(4, &colors[0]);

    Set_Font_Style_Shadow_Down(4, 15, 0, 0);

    Set_Outline_Color(0);

    for(itr = 0; itr < 50; itr++)
    {
        _help_entries[itr].help_idx = ST_UNDEFINED;
    }

    Set_Page_Off();

    // TODO  G_USW_DrawEHLines();
    Redraw_Expanding_Box_Lines();  /* CLAUDE */  /* asm: call j_G_USW_DrawEHLines - was a TODO comment */

    Set_Window(SCREEN_XMIN, SCREEN_YMIN, SCREEN_XMAX, m_ulw_height);

    Clipped_Draw(m_ulw_start_x, m_ulw_start_y, _unitlist_background_seg);

    Reset_Window();

    Draw(m_ulw_start_x, m_ulw_height, _unitlist_bottom_seg);

    if(m_ulw_unit_owner_idx == NEUTRAL_PLAYER_IDX)
    {
        if((_unit_type_table[_UNITS[m_ulw_troops[0]].type].Abilities & UA_FANTASTIC) == 0)
        {
            stu_strcpy(GUI_String_1, str_Raiders);  // "Raiders"
        }
        else
        {
            stu_strcpy(GUI_String_1, str_RampagingMonsters);  // "Rampaging Monsters"
        }
    }
    else
    {
        stu_strcpy(GUI_String_1, _players[m_ulw_unit_owner_idx].name);
        stu_strcat(GUI_String_1, str_Units);  // " Units"
    }

    Set_Font_Style_Outline(4, 15, 0, 0);

    Set_Outline_Color(252);

    Print_Centered((m_ulw_start_x + 118), (m_ulw_start_y + 7), GUI_String_1);


    x_start = (m_ulw_start_x + ULW_IDK_dim1);

    y_start = (m_ulw_start_y + ULW_IDK_dim2);


    for(itr = 0; itr < m_ulw_troop_count; itr++)
    {
        unit_type = _UNITS[m_ulw_troops[itr]].type;

        if(_UNITS[m_ulw_troops[itr]].owner_idx == _current_player_idx)
        {
            Draw_Unit_Picture(x_start, y_start, m_ulw_troops[itr], 1);
        }
        else
        {
            Draw_Unit_Picture(x_start, y_start, m_ulw_troops[itr], 3);
        }

        hero_unit_idx = _UNITS[m_ulw_troops[itr]].Hero_Slot;

        if(hero_unit_idx == ST_UNDEFINED)
        {
            stu_strcpy(GUI_String_1, *_unit_type_table[unit_type].name);
        }
        else
        {
            stu_strcpy(GUI_String_1, _players[_UNITS[m_ulw_troops[itr]].owner_idx].Heroes[hero_unit_idx].name);
        }

        colors[0] = 197;
        colors[1] = 255;
        colors[2] = 80;
        colors[3] = 255;
        Set_Font_Colors_15(2, &colors[0]);
        Set_Font_Style_Outline(2, 15, 0, 0);
        Set_Outline_Color(251);

        Print((x_start + 24), (y_start + 5), GUI_String_1);


        temp_unit_type = _UNITS[m_ulw_troops[itr]].type;

        Load_Battle_Unit(m_ulw_troops[itr], global_battle_unit);

        _UNITS[m_ulw_troops[itr]].type = (uint8_t)temp_unit_type;

        colors[0] = 250;
        colors[1] = 252;
        Set_Font_Colors_15(1, &colors[0]);
        Set_Font_Style(1, 15, 0, 0);
        Set_Outline_Color(252);


        stat_x = (m_ulw_start_x + 140);

        stat_y = (y_start + 7);

        Draw_Unit_List_Stats(stat_x, stat_y, *global_battle_unit, global_battle_unit->ranged_type);     // bug: should be Move_Flags

        y_start += 19;
    }


// DEDU What's with the sizeof(50)?
// TODO  _help_entries
// mov     ax, [m_ulw_troop_count]
// mov     dx, 50
// imul    dx
// mov     dx, [m_ulw_start_x]
// mov     bx, ax
// mov     [_help_entries.help_00.x1+bx], dx
// mov     ax, [m_ulw_troop_count]
// mov     dx, 50
// imul    dx
// mov     dx, [m_ulw_start_y]
// mov     bx, ax
// mov     [_help_entries.help_00.y1+bx], dx
// mov     ax, [m_ulw_troop_count]
// mov     dx, 50
// imul    dx
// mov     dx, [m_ulw_start_x]
// add     dx, 237
// mov     bx, ax
// mov     [_help_entries.help_00.x2+bx], dx
// mov     ax, [m_ulw_troop_count]
// mov     dx, 50
// imul    dx
// mov     dx, [m_ulw_height]
// add     dx, 4
// mov     bx, ax
// mov     [_help_entries.help_00.y2+bx], dx
// mov     ax, [m_ulw_troop_count]
// mov     dx, 50
// imul    dx
// mov     bx, ax
// mov     [word ptr _help_entries.help_00.entry_idx+bx], HLP_UNIT_LIST


    Cycle_Unit_Enchantment_Animation();


}


// WZD o79p03
void Unit_List_Window_Add_Fields(int16_t flag)
{
    int16_t x1 = 0;
    // TODO  int16_t ULW_fields_flag = 0;
    int16_t itr_max_stack = 0;
    int16_t itr_troops = 0;
    int16_t y1 = 0;

    for(itr_max_stack = 0; itr_max_stack < MAX_STACK; itr_max_stack++)
    {
        ULW_stack_fields[itr_max_stack] = INVALID_FIELD;
    }

    _ulw_window_field = INVALID_FIELD;

    if(flag == ST_TRUE)
    {
        x1 = (m_ulw_start_x + ULW_IDK_dim1);
        y1 = (m_ulw_start_y + ULW_IDK_dim2);

        for(itr_troops = 0; itr_troops < m_ulw_troop_count; itr_troops++)
        {
            ULW_stack_fields[itr_troops] = Add_Hidden_Field(x1, y1, (x1 + 222), (y1 + 18), str_emptystring__ovr079, ST_UNDEFINED);
            y1 += 19;
        }

        _ulw_window_field = Add_Hidden_Field(m_ulw_start_x, m_ulw_start_y, (m_ulw_start_x + 237), (m_ulw_height + 4), str_emptystring__ovr079, ST_UNDEFINED);
    }

    _ulw_full_screen_ESC_field = Add_Hidden_Field(SCREEN_XMIN, SCREEN_YMIN, SCREEN_XMAX, SCREEN_YMAX, str_hotkey_ESC__ovr079, ST_UNDEFINED);

}