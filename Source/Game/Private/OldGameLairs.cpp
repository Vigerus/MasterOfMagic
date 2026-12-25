#include "OldGameLairs.h"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <optional>
#include <variant>
#include <vector>

#include "PlayerDecisions.h"

#include "Fields.h"
#include "Fonts.h"
#include "GENDRAW.h"
#include "Graphics.h"
#include "LBX_Load.h"
#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "MOX_SET.h"
#include "SOUND.h"

#include "CITYCALC.h"
#include "Combat.h"
#include "HIRE.h"
#include "ItemMake.h"
#include "ItemScrn.h"
#include "Lair.h"
#include "MainScr.h"
#include "MainScr_Maps.h"
#include "OldGameBridge.h"
#include "OldGameBridgeHelpers.h"
#include "OldGameHeroes.h"
#include "Spellbook.h"

namespace OldGameBridge
{

namespace
{

// Writes what the module knows into the window.
void RefreshWindow()
{
    WriteLairs(GetLairs().GetAll());
}


void ShowItems(const FItemsFound & Found)
{
    const int16_t PreviousScreen = current_screen;
    ShowMapBehindWindow();

    std::vector<int16_t> Slots;
    for(const FItemId Item : Found.Items)
    {
        Slots.push_back(ToItemSlot(Item));
    }
    item_pool_in_process = ST_TRUE;
    m_item_wx = Found.Position.Square.X;
    m_item_wy = Found.Position.Square.Y;
    m_item_wp = static_cast<int16_t>(Found.Position.Plane);
    Process_Item_Pool(static_cast<int16_t>(Slots.size()), Slots.data());
    item_pool_in_process = ST_FALSE;

    current_screen = PreviousScreen;
}


void ShowEvent(const FGameEvent & Event)
{
    if(const FLairCleared * Cleared = std::get_if<FLairCleared>(&Event))
    {
        Lair_Treasure_Popup(Cleared->Reward, 60);
    }
    else if(const FItemsFound * Found = std::get_if<FItemsFound>(&Event))
    {
        ShowItems(*Found);
    }
}


// The old windows ask a person.
class FPersonAtTheScreen final : public IPlayerDecisions
{
public:
    bool EnterLair(const FLairQuestion & Question) override
    {
        if(magic_set.event_music == ST_TRUE)
        {
            const SAMB_ptr Music = LBX_Reload(music_lbx_file__ovr083, MUSIC_Site_Discovery, SND_Music_Segment);
            Play_Sound(Music, lbxload_entry_length);
        }
        const bool bEnters = Do_Lair_Confirm(Question);
        Play_Background_Music();
        if(!Question.Guard)
        {
            ShowMapBehindWindow();      // after a battle FightGuards() does it
        }
        return bEnters;
    }

    // The window also hires the hero, because it shows the unit. FOldUnits::AddPrisoner() only moves it to the lair.
    bool AcceptPrisoner(const FPrisonerQuestion & Question) override
    {
        Set_Draw_Active_Stack_Always();
        const bool bAccepts = (Hire_Hero_Popup(FindFreeHeroSlot(_current_player_idx), static_cast<int16_t>(ToIndex(Question.Hero)), 2) == ST_TRUE);
        Reset_Draw_Active_Stack();
        return bAccepts;
    }
};


// Computer players look at the guards before they move, so they always enter. They never take a prisoner.
class FOldComputerPlayer final : public IPlayerDecisions
{
public:
    bool EnterLair(const FLairQuestion &) override { return true; }
    bool AcceptPrisoner(const FPrisonerQuestion &) override { return false; }
};

} // namespace


void ShowMapBehindWindow()
{
    Clear_Fields();
    Allocate_Reduced_Map();
    Clear_Palette_Changes(0, 255);
    Set_Palette_Changes(0, 223);
    Update_Remap_Gray_Palette();
    Set_Page_Off();
    Main_Screen_Draw();
    PageFlip_FX();
    Copy_On_To_Off_Page();
}


const ILairs & GetLairs()
{
    return GetSession().GetLairs();
}


bool AreLairsInStep()
{
    // The window has slots instead of IDs, and only knows what the person has found.
    const auto KeepWhatTheWindowHas = [](std::vector<FLair> Lairs)
    {
        const auto IsNoPerson = [](FWizardId Wizard) { return ToPlayerIndex(Wizard) != HUMAN_PLAYER_IDX; };
        for(FLair & Lair : Lairs)
        {
            Lair.Id = {};
            std::erase_if(Lair.FoundBy, IsNoPerson);
            std::erase_if(Lair.FoughtBy, IsNoPerson);
        }
        return Lairs;
    };
    return KeepWhatTheWindowHas(GetLairs().GetAll()) == KeepWhatTheWindowHas(ReadLairs());
}


bool HasLair(int X, int Y, int Plane)
{
    return GetLairs().FindAt(MakePosition(X, Y, Plane)).has_value();
}


int16_t FindLairSlot(int X, int Y, int Plane)
{
    const std::optional<FLairId> Id = GetLairs().FindAt(MakePosition(X, Y, Plane));
    if(!Id)
    {
        return ST_UNDEFINED;
    }
    const std::vector<FLair> Lairs = GetLairs().GetAll();
    const auto Found = std::find_if(Lairs.begin(), Lairs.end(), [Id](const FLair & Lair) { return Lair.Id == *Id; });
    return static_cast<int16_t>(Found - Lairs.begin());
}


void GenerateLairs()
{
    GetSession().GetLairs().Generate(ReadLairSites(), ReadSettings());
    RefreshWindow();
}


ELairResult EnterLair(int Slot, int PlayerIndex)
{
    const FLair Lair = GetLairs().GetAll()[static_cast<size_t>(Slot)];
    const FWizardId Wizard = ToWizardId(PlayerIndex);
    assert(Wizard.IsValid() && "monsters do not visit lairs");

    Clear_Fields();
    notify_draw_offscr = ST_FALSE;

    ELairResult Result = ELairResult::Declined;
    const bool bIsPerson = (PlayerIndex == _current_player_idx);
    if(bIsPerson)
    {
        const FDelegateHandle Windows = GetSession().GetEvents().Add(ShowEvent);
        FPersonAtTheScreen Decisions;
        Result = GetSession().GetLairs().Enter(Lair.Id, Wizard, Decisions);
    }
    else
    {
        FOldComputerPlayer Decisions;
        Result = GetSession().GetLairs().Enter(Lair.Id, Wizard, Decisions);
    }
    RefreshWindow();
    if(Result == ELairResult::Declined)
    {
        return Result;
    }

    // Move_Units() goes on with these. Without a battle nobody else sets them.
    _combat_wx = Lair.Position.Square.X;
    _combat_wy = Lair.Position.Square.Y;
    _combat_wp = static_cast<int16_t>(Lair.Position.Plane);
    if(bIsPerson)
    {
        Check_Research_Spell_Is_Known(0);
    }
    return Result;
}


void AddRuins(FMapPosition Position, const std::vector<FLairGuards> & Guards, int Gold)
{
    GetSession().GetLairs().AddRuins(Position, Guards, Gold);
    RefreshWindow();
}

} // namespace OldGameBridge
