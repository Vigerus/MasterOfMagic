#include "Hotseat.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "FLIC_Draw.h"
#include "Fields.h"
#include "Fonts.h"
#include "Graphics.h"
#include "Input.h"
#include "LBX_Load.h"
#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "MOX_KEYS.h"
#include "MOX_T4.h"
#include "STU_GRAF.h"
#include "Archive.h"
#include "STU_LOG.h"
#include "TownMemory.h"
#include "UnitMemory.h"
#include "OldGameBridge.h"
#include "OldGameBridgeHelpers.h"
#include "VideoPages.h"

#include "Combat.h"
#include "DIPLOMAC.h"
#include "GENDRAW.h"
#include "MOX_SET.h"
#include "REPORT.h"
#include "Explore.h"
#include "KnownWorld.h"
#include "LOADER.h"
#include "MainScr.h"
#include "MainScr_Maps.h"
#include "MOM_SCR.h"
#include "NEXTTURN.h"
#include "OverSpel.h"
#include "UNITSTK.h"

namespace
{

// What the globals with the same names hold for this person
struct FTurnMessages
{
    decltype(::g_bldg_msg_ctr) Buildings_Count = {};
    decltype(::MSG_Building_Complete) Building_Complete = {};
    decltype(::MSG_CityLost_Count) CityLost_Count = {};
    decltype(::MSG_CityLost_Names) CityLost_Names = {};
    decltype(::MSG_CityGained_Count) CityGained_Count = {};
    decltype(::MSG_CityGained_Array) CityGained_Array = {};
    decltype(::MSG_BldLost_Count) BldLost_Count = {};
    decltype(::MSG_BldLost_Array) BldLost_Array = {};
    decltype(::MSG_UnitKilled_Count) UnitKilled_Count = {};
    decltype(::MSG_UnitKilled_Array) UnitKilled_Array = {};
    decltype(::MSG_CityGrowth_Count) CityGrowth_Count = {};
    decltype(::MSG_CityGrowth_Array) CityGrowth_Array = {};
    decltype(::MSG_CityDeath_Count) CityDeath_Count = {};
    decltype(::MSG_CityDeath_Array) CityDeath_Array = {};
    decltype(::MSG_UEsLost_Count) UEsLost_Count = {};
    decltype(::MSG_UEsLost_Array) UEsLost_Array = {};
    decltype(::MSG_CEsLost_Count) CEsLost_Count = {};
    decltype(::MSG_CEsLost_Array) CEsLost_Array = {};
    decltype(::MSG_GEs_Lost) GEs_Lost = {};
};

struct FSeat
{
    FTurnMessages Messages;
    std::vector<std::string> Notices;
    bool bGetsReport = false;           // the turn was calculated since the last own turn
    std::vector<uint8_t> Explored = std::vector<uint8_t>(NUM_PLANES * WORLD_SIZE, 0);
    std::array<s_INACTV_HERO, NUM_HERO_TYPES> HeroNames = {};
    uint16_t GrandVizier = ST_FALSE;
    int16_t MapX = 0;
    int16_t MapY = 0;
    int16_t MapPlane = 0;
    int16_t ActiveX = 0;
    int16_t ActiveY = 0;
    // Always up to date, also for the one at the screen
    UTownMemory Towns;
    UUnitMemory Units;
    bool bHasMemory = true;             // not after loading an older save

    void Serialize(FArchive & Archive)
    {
        Archive << Explored;
        Archive.Require(Explored.size() == (NUM_PLANES * WORLD_SIZE));
        for(s_INACTV_HERO & Hero : HeroNames)
        {
            for(char & Letter : Hero.name) { Archive << Letter; }
            Archive << Hero.experience_points;
        }
        Archive << GrandVizier << MapX << MapY << MapPlane << ActiveX << ActiveY << Towns;
        if(Archive.Version() >= 2)
        {
            Archive << Units << bHasMemory;
        }
    }
};

// Only those who are not at the screen are up to date.
std::array<FSeat, NUM_PLAYERS> Seats;

// In a save, and until the modules have taken over the game, FSeenUnit::Id is the slot of the unit + 1.
bool are_unit_ids_slots = false;


void Change_Unit_Ids(std::array<FSeat, NUM_PLAYERS> & People, const std::function<FUnitId(FUnitId)> & GetNewId)
{
    for(FSeat & Seat : People)
    {
        Seat.Units.ChangeIds(GetNewId);
    }
}


void Swap(FTurnMessages & Messages)
{
    std::swap(Messages.Buildings_Count, ::g_bldg_msg_ctr);
    std::swap(Messages.Building_Complete, ::MSG_Building_Complete);
    std::swap(Messages.CityLost_Count, ::MSG_CityLost_Count);
    std::swap(Messages.CityLost_Names, ::MSG_CityLost_Names);
    std::swap(Messages.CityGained_Count, ::MSG_CityGained_Count);
    std::swap(Messages.CityGained_Array, ::MSG_CityGained_Array);
    std::swap(Messages.BldLost_Count, ::MSG_BldLost_Count);
    std::swap(Messages.BldLost_Array, ::MSG_BldLost_Array);
    std::swap(Messages.UnitKilled_Count, ::MSG_UnitKilled_Count);
    std::swap(Messages.UnitKilled_Array, ::MSG_UnitKilled_Array);
    std::swap(Messages.CityGrowth_Count, ::MSG_CityGrowth_Count);
    std::swap(Messages.CityGrowth_Array, ::MSG_CityGrowth_Array);
    std::swap(Messages.CityDeath_Count, ::MSG_CityDeath_Count);
    std::swap(Messages.CityDeath_Array, ::MSG_CityDeath_Array);
    std::swap(Messages.UEsLost_Count, ::MSG_UEsLost_Count);
    std::swap(Messages.UEsLost_Array, ::MSG_UEsLost_Array);
    std::swap(Messages.CEsLost_Count, ::MSG_CEsLost_Count);
    std::swap(Messages.CEsLost_Array, ::MSG_CEsLost_Array);
    std::swap(Messages.GEs_Lost, ::MSG_GEs_Lost);
}


// The globals with the memory
void Swap(FSeat & Seat)
{
    std::swap_ranges(Seat.Explored.begin(), Seat.Explored.end(), _square_explored);
    std::swap_ranges(Seat.HeroNames.begin(), Seat.HeroNames.end(), hero_names_table);
    std::swap(Seat.GrandVizier, grand_vizier);
    Swap(Seat.Messages);
    std::swap(Seat.MapX, _map_x);
    std::swap(Seat.MapY, _map_y);
    std::swap(Seat.MapPlane, _map_plane);
    std::swap(Seat.ActiveX, _active_world_x);
    std::swap(Seat.ActiveY, _active_world_y);
}


bool IsStillPlaying(int player_idx)
{
    return (_FORTRESSES[player_idx].active == ST_TRUE) || (_players[player_idx].casting_spell_idx == ToIndex(ESpell::SpellOfReturn));
}


void Update_Map()
{
    _prev_world_x = _map_x;             // the drawing goes by these
    _prev_world_y = _map_y;
    Update_Scouted_And_Contacted();     // what this person sees now
    _unit_stack_count = 0;
    Set_Unit_Draw_Priority();
    Reset_Stack_Draw_Priority();
    Set_Entities_On_Map_Window(_map_x, _map_y, _map_plane);
    Reset_Map_Draw();
}


// What Next_Turn_Calc() and Next_Turn_Proc() show to a single person, in the same order
void Show_Report(int16_t player_idx)
{
    FSeat & Seat = Seats[static_cast<size_t>(player_idx)];
    Set_Mouse_List(1, mouse_list_default);
    if(g_timestop_player_num == 0)
    {
        Check_Spell_Research(player_idx);
        Determine_Offer_For(player_idx);
        NPC_To_Human_Diplomacy();
    }
    Cache_Graphics_Overland();
    Set_Mouse_List(1, mouse_list_default);
    for(std::string & Notice : std::exchange(Seat.Notices, {}))
    {
        Warn0(Notice.data());
    }
    if(magic_set.end_of_turn_summary == ST_TRUE)
    {
        Chancellor_Screen(0);
    }
    Show_Town_Messages();
    g_bldg_msg_ctr = 0;
    if((_players[player_idx].casting_cost_remaining <= 0) && (_players[player_idx].casting_spell_idx > ToIndex(ESpell::None)))
    {
        Cast_Spell_Overland(player_idx);
        magic_master_idx = Get_Winner();
    }
}


void Start_Turn(int16_t player_idx)
{
    Take_Seat(player_idx);
    Hand_Over_Popup(player_idx);
    Update_Scouted_And_Contacted();
    Forget_Squares_Seen_Before();
    Update_Map();
    Cache_Graphics_Overland();
    if(std::exchange(Seats[static_cast<size_t>(player_idx)].bGetsReport, false))
    {
        Show_Report(player_idx);
        Update_Map();
        Cache_Graphics_Overland();
    }
    all_units_moved = ST_FALSE;
    WIZ_NextIdleStack(player_idx, &_map_x, &_map_y, &_map_plane);
    _prev_world_x = _map_x;
    _prev_world_y = _map_y;
    Reset_Draw_Active_Stack();
    current_screen = (magic_master_idx == ST_UNDEFINED) ? scr_Main_Screen : scr_Main_Menu_Screen;
}


std::string GetFileName(int16_t save_gam_idx)
{
    return "HOTSEAT" + std::to_string(save_gam_idx + 1) + ".DAT";
}


std::string GetSaveName(int16_t save_gam_idx)
{
    return "SAVE" + std::to_string(save_gam_idx + 1) + ".GAM";
}


constexpr std::array<char, 4> PeopleId = {'P', 'E', 'O', 'P'};


// The file ends with the data, its size and PeopleId. Empty: it has none.
std::vector<uint8_t> Read_People(const std::string & file_name)
{
    std::vector<uint8_t> Data;
    FILE * file = STU_GRAF_Open_User(file_name.c_str(), "rb");
    if(file == nullptr)
    {
        return Data;
    }
    constexpr long tail_size = static_cast<long>(sizeof(uint32_t) + PeopleId.size());
    uint32_t size = 0;
    std::array<char, 4> Id = {};
    fseek(file, 0, SEEK_END);
    const long file_size = ftell(file);
    if((file_size > tail_size) && (fseek(file, -tail_size, SEEK_END) == 0) && (fread(&size, sizeof(size), 1, file) == 1) && (fread(Id.data(), Id.size(), 1, file) == 1)
        && (Id == PeopleId) && (static_cast<long>(size) <= (file_size - tail_size)) && (fseek(file, -(tail_size + static_cast<long>(size)), SEEK_END) == 0))
    {
        Data.resize(size);
        if(fread(Data.data(), 1, size, file) != size)
        {
            Data.clear();
        }
    }
    fclose(file);
    return Data;
}


// The first hotseat versions wrote a file next to the save game.
void Load_Old_Hotseat(int16_t save_gam_idx)
{
    FILE * file = STU_GRAF_Open_User(GetFileName(save_gam_idx).c_str(), "rb");
    if(file == nullptr)
    {
        return;
    }
    int16_t head[2] = {1, 0};
    bool bIsGood = (fread(head, sizeof(head), 1, file) == 1) && (head[0] >= 1) && (head[0] <= _num_players) && (head[1] >= 0) && (head[1] < head[0]);
    for(int16_t player_idx = 0; bIsGood && (player_idx < head[0]); player_idx++)
    {
        FSeat & Seat = Seats[static_cast<size_t>(player_idx)];
        int16_t Numbers[6] = {};
        bIsGood = (fread(Seat.Explored.data(), Seat.Explored.size(), 1, file) == 1) && (fread(Seat.HeroNames.data(), sizeof(Seat.HeroNames), 1, file) == 1)
            && (fread(Numbers, sizeof(Numbers), 1, file) == 1);
        Seat.GrandVizier = static_cast<uint16_t>(Numbers[0]);
        Seat.MapX = Numbers[1];
        Seat.MapY = Numbers[2];
        Seat.MapPlane = Numbers[3];
        Seat.ActiveX = Numbers[4];
        Seat.ActiveY = Numbers[5];
    }
    fclose(file);
    if(bIsGood)
    {
        _person_count = head[0];
        _person_at_screen = head[1];        // the save game has the globals of this one
        _current_player_idx = head[1];
    }
}

} // namespace


void Take_Seat(int16_t player_idx)
{
    if(player_idx == _person_at_screen)
    {
        return;
    }
    Swap(Seats[static_cast<size_t>(_person_at_screen)]);
    Swap(Seats[static_cast<size_t>(player_idx)]);
    _person_at_screen = player_idx;
    _current_player_idx = player_idx;
}


FSeatGuard::FSeatGuard(int player_idx)
    : previous_seat(_person_at_screen)
{
    if(Is_Person(player_idx))
    {
        Take_Seat(static_cast<int16_t>(player_idx));
    }
}


FSeatGuard::~FSeatGuard()
{
    Take_Seat(previous_seat);
}


void Start_Hotseat(int16_t person_count)
{
    are_unit_ids_slots = false;
    _person_count = person_count;
    for(FSeat & Seat : Seats)
    {
        Seat.Messages = {};
        Seat.Notices.clear();
        Seat.bGetsReport = false;
        Seat.Towns = {};
        Seat.Units = {};
        Seat.bHasMemory = true;
    }
    for(int16_t player_idx = 1; player_idx < person_count; player_idx++)
    {
        FSeat & Seat = Seats[static_cast<size_t>(player_idx)];
        Seat.HeroNames = {};
        Seat.GrandVizier = ST_FALSE;
        const s_FORTRESS & fortress = _FORTRESSES[player_idx];
        Seat.MapPlane = fortress.wp;
        Seat.ActiveX = fortress.wx;
        Seat.ActiveY = fortress.wy;
        Center_Map(&Seat.MapX, &Seat.MapY, fortress.wx, fortress.wy, fortress.wp);
    }
}


bool Gets_Report_Later(int player_idx)
{
    return (_person_count > 1) && Is_Person(player_idx);
}


void Expect_Reports()
{
    for(int16_t player_idx = 0; player_idx < _person_count; player_idx++)
    {
        Seats[static_cast<size_t>(player_idx)].bGetsReport = true;
    }
}


void Tell_Person(const std::string & text)
{
    std::string Text = text;
    if(_person_count == 1)
    {
        Warn0(Text.data());
        return;
    }
    Seats[static_cast<size_t>(_person_at_screen)].Notices.push_back(Text);
}


bool Pass_Seat_To_Next_Person()
{
    Remember_What_Is_In_Sight();
    if((_person_count > 1) && (_players[_person_at_screen].researching_spell_idx <= ToIndex(ESpell::None)))
    {
        Check_Spell_Research(_person_at_screen);        // chooses the first spell
    }
    for(int16_t player_idx = static_cast<int16_t>(_person_at_screen + 1); player_idx < _person_count; player_idx++)
    {
        if(IsStillPlaying(player_idx))
        {
            Start_Turn(player_idx);
            return true;
        }
    }
    Take_Seat(0);
    return false;
}


void Start_Turn_Of_First_Person()
{
    if(_person_count < 2)
    {
        return;
    }
    if(!IsStillPlaying(0))
    {
        Pass_Seat_To_Next_Person();
        return;
    }
    Start_Turn(0);
}


void Hand_Over_Popup(int16_t player_idx)
{
    char File[] = "WIZARDS";
    char EnterText[] = { ST_KEY_ENTER, 0 };
    char EscapeText[] = "\x1B";
    char Hotkey[] = "O";
    char Button[] = "Ok";
    std::string Text = std::string(static_cast<const char *>(_players[player_idx].name)) + "'s turn";

    Clear_Fields();
    Deactivate_Auto_Function();
    Load_Palette(0, -1, 0);
    Apply_Palette();
    const SAMB_ptr Portrait = LBX_Reload(File, _players[player_idx].wizard_id, _screen_seg);
    const auto Draw_Popup = [&]
    {
        Fill(SCREEN_XMIN, SCREEN_YMIN, SCREEN_XMAX, SCREEN_YMAX, 0);
        Draw(106, 20, Portrait);
        Set_Font_Style(4, 4, 4, 4);
        Set_Outline_Color(0);
        Print_Centered(160, 142, Text.data());
    };
    Set_Outline_Color(0);
    Set_Font_Style(4, 4, 0, 0);
    Set_Button_Down_Offsets(1, 1);
    const int16_t OkButton = Add_Button_Field(133, 165, Button, red_button_seg, Hotkey, ST_UNDEFINED);
    const int16_t EnterKey = Add_Hot_Key(EnterText);
    const int16_t EscapeKey = Add_Hot_Key(EscapeText);
    Set_Page_Off();
    Draw_Popup();
    Draw_Fields();
    PageFlip_FX();
    Set_Input_Delay(2);
    int16_t Input = 0;
    while((Input != OkButton) && (Input != EnterKey) && (Input != EscapeKey))
    {
        Input = Get_Input();
        Set_Page_Off();
        Draw_Popup();
        PageFlip_FX();
    }
    Clear_Fields();
    // The next screen may bring other colors.
    Set_Page_Off();
    Fill(SCREEN_XMIN, SCREEN_YMIN, SCREEN_XMAX, SCREEN_YMAX, 0);
    PageFlip_FX();
}


UTownMemory & Get_Town_Memory()
{
    return Seats[static_cast<size_t>(_person_at_screen)].Towns;
}


UUnitMemory & Get_Unit_Memory()
{
    return Seats[static_cast<size_t>(_person_at_screen)].Units;
}


void Save_People(int16_t save_gam_idx)
{
    std::array<FSeat, NUM_PLAYERS> SavedSeats = Seats;
    if(!are_unit_ids_slots)
    {
        Change_Unit_Ids(SavedSeats, [](FUnitId Unit) { return FUnitId(OldGameBridge::ToUnitSlot(Unit) + 1); });
    }
    FArchive Archive;
    Archive.Block("People", 2, [&]
    {
        Archive << _person_count << _person_at_screen;
        for(int player_idx = 0; player_idx < _person_count; player_idx++)
        {
            Archive << SavedSeats[static_cast<size_t>(player_idx)];
        }
    });
    FILE * file = STU_GRAF_Open_User(GetSaveName(save_gam_idx).c_str(), "ab");
    if(file == nullptr)
    {
        return;
    }
    const uint32_t size = static_cast<uint32_t>(Archive.GetData().size());
    fwrite(Archive.GetData().data(), 1, size, file);
    fwrite(&size, sizeof(size), 1, file);
    fwrite(PeopleId.data(), PeopleId.size(), 1, file);
    fclose(file);
}


void Load_People(int16_t save_gam_idx)
{
    Start_Hotseat(1);
    _person_at_screen = 0;
    _current_player_idx = 0;
    std::vector<uint8_t> Data = Read_People(GetSaveName(save_gam_idx));
    if(Data.empty())
    {
        Load_Old_Hotseat(save_gam_idx);
        std::ranges::for_each(Seats, [](FSeat & Seat) { Seat.bHasMemory = false; });
        return;
    }
    FArchive Archive(std::move(Data));
    int16_t person_count = 1;
    int16_t person_at_screen = 0;
    std::array<FSeat, NUM_PLAYERS> LoadedSeats;
    Archive.Block("People", 2, [&]
    {
        Archive << person_count << person_at_screen;
        Archive.Require((person_count >= 1) && (person_count <= _num_players) && (person_at_screen >= 0) && (person_at_screen < person_count));
        for(int player_idx = 0; !Archive.HasError() && (player_idx < person_count); player_idx++)
        {
            Archive << LoadedSeats[static_cast<size_t>(player_idx)];
        }
    });
    if(Archive.HasError())
    {
        LOG_ERROR(LOG_CAT_LOADSAVE, "The people in %s are damaged", GetSaveName(save_gam_idx).c_str());
        Seats[0].bHasMemory = false;
        return;
    }
    Seats = std::move(LoadedSeats);
    are_unit_ids_slots = true;
    _person_count = person_count;
    _person_at_screen = person_at_screen;       // the save game has the globals of this one
    _current_player_idx = person_at_screen;
}


void Connect_Loaded_People()
{
    if(std::exchange(are_unit_ids_slots, false))
    {
        Change_Unit_Ids(Seats, [](FUnitId Slot)
        {
            const int unit_idx = static_cast<int>(Slot.GetValue()) - 1;
            return (unit_idx < _units) ? OldGameBridge::ToUnitId(unit_idx) : FUnitId();
        });
    }
    for(int16_t player_idx = 0; player_idx < _person_count; player_idx++)
    {
        if(!std::exchange(Seats[static_cast<size_t>(player_idx)].bHasMemory, true))
        {
            const FSeatGuard Seat(player_idx);
            Remember_Explored_Towns();
        }
    }
}
