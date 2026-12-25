#include "OldGameHeroes.h"
#include <algorithm>
#include <string>

#include "IDecisionMaker.h"


#include <algorithm>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>
#include <vector>

#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "MOX_DEF.h"
#include "LBX_Load.h"
#include "stu_compat.h"

#include "CITYCALC.h"
#include "NEXTTURN.h"
#include "OldGameBridge.h"
#include "OldGameBridgeHelpers.h"
#include "OldGameUnits.h"
#include "Spells130.h"

using namespace OldGameBridge;

namespace
{

FMapPosition GetFortress(int Player)
{
    const s_FORTRESS & Fortress = _FORTRESSES[Player];
    return MakePosition(Fortress.wx, Fortress.wy, Fortress.wp);
}


// The first name he had, not the one that a person has given him
void LoadHeroName(int Player, int UnitType, int Slot)
{
    char FileName[] = "NAMES";
    constexpr uint16_t NameSize = LEN_HERO_NAME - 1;        // The last byte stays, and is saved.
    char Name[LEN_HERO_NAME];
    std::memcpy(Name, _players[Player].Heroes[Slot].name, LEN_HERO_NAME);
    LBX_Load_Data_Static(FileName, 0, reinterpret_cast<SAMB_ptr>(Name), static_cast<uint16_t>((Player * NUM_HERO_TYPES) + UnitType), 1, NameSize);
    _players[Player].Heroes[Slot].name.SetBytes(Name);
}


s_HERO & GetOldHero(int Player, int UnitType)
{
    return _HEROES2_writable[Player]->heroes[UnitType];
}


// Who offers himself has at most this level, also when he had more before.
void LimitHeroLevel(int Player, int UnitType)
{
    s_HERO & Old = GetOldHero(Player, UnitType);
    if(Old.Level > HL_GRANDLORD)
    {
        Old.Level = HL_GRANDLORD;
        TakeOverHeroes(ToWizardId(Player));
    }
}


void SetLevel(int UnitSlot, int Level)
{
    _UNITS[UnitSlot].Level = Level;
    _UNITS[UnitSlot].XP = TBL_Experience[Level];
}


// Original bug: there are too many units for a new one, and the last one becomes the hero, whoever that is.
void MakeLastUnitAHero(int Player, int UnitType, int Level)
{
    const int16_t Slot = FindFreeHeroSlot(Player);
    if(Slot == ST_UNDEFINED)
    {
        return;
    }
    s_UNIT & Unit = _UNITS[_units - 1];
    Unit.Finished = ST_FALSE;
    Unit.moves2 = Unit.moves2_max;
    Unit.Hero_Slot = Slot;

    s_OWNED_HERO & Gear = _players[Player].Heroes[Slot];
    Gear.unit_idx = _units - 1;
    Hero_Slot_Types(static_cast<int16_t>(UnitType), Gear.Item_Slots);
    for(TOldUnitField<int16_t> & Item : Gear.Items)
    {
        Item = ST_UNDEFINED;
    }
    LoadHeroName(Player, UnitType, Slot);
    SetLevel(_units - 1, Level);
}


// After the module has a new hero: he gets the slot behind the last unit.
void ShowNewHero()
{
    // The original keeps what an earlier unit had there, and saves it.
    const int8_t RoadX = _UNITS[_units].Rd_From_X;
    const int8_t RoadY = _UNITS[_units].Rd_From_Y;
    RefreshUnits();
    s_UNIT & Unit = _UNITS[_units - 1];
    Unit.Rd_From_X = RoadX;
    Unit.Rd_From_Y = RoadY;
}

} // namespace


namespace OldGameBridge
{

bool AreHeroesInStep()
{
    const std::vector<FWizardId> Wizards = GetWizards().GetAll();
    return std::all_of(Wizards.begin(), Wizards.end(), [](FWizardId Wizard) { return GetSession().GetUnits().GetHeroes(Wizard) == ReadHeroes(Wizard); });
}


int16_t PickRandomHero(int Player, bool bIsFree, int Class)
{
    if((_units + 1) >= MAX_UNIT_COUNT)
    {
        return ST_UNDEFINED;
    }
    const std::optional<EUnitType> Hero = GetSession().GetUnits().PickHero(ToWizardId(Player), static_cast<EHeroClass>(Class),
        bIsFree ? std::nullopt : std::optional(GetFame(Player)));
    return Hero ? static_cast<int16_t>(ToIndex(*Hero)) : static_cast<int16_t>(ST_UNDEFINED);
}


int CountDeadHeroes(int Player)
{
    return static_cast<int>(GetSession().GetUnits().GetHeroes(ToWizardId(Player)).GetDead().size());
}


int16_t FindFreeHeroSlot(int Player)
{
    return static_cast<int16_t>(GetSession().GetUnits().FindFreeHeroSlot(ToWizardId(Player)).value_or(ST_UNDEFINED));
}


void HireHero(int Player, int UnitType)
{
    const FWizardId Wizard = ToWizardId(Player);
    const EUnitType Type = static_cast<EUnitType>(UnitType);
    LimitHeroLevel(Player, UnitType);
    if(!HasRoomForUnit(Player))
    {
        MakeLastUnitAHero(Player, UnitType, std::max<int>(GetOldHero(Player, UnitType).Level, 0));
        return;
    }
    if(GetSession().GetUnits().Hire(Wizard, Type, GetFortress(Player)))
    {
        ShowNewHero();
        LoadHeroName(Player, UnitType, _UNITS[_units - 1].Hero_Slot);
        // Free again until he is accepted: the window for hiring shows the mana of a caster only then.
        TakeOverHeroes(Wizard);
    }
}


void ResurrectHero(int Player, int UnitType)
{
    const FWizardId Wizard = ToWizardId(Player);
    const EUnitType Type = static_cast<EUnitType>(UnitType);
    const FHero * Dead = GetSession().GetUnits().GetHeroes(Wizard).Find(Type);
    const int Level = (Dead != nullptr) ? Dead->Level : 0;
    if(!HasRoomForUnit(Player))
    {
        MakeLastUnitAHero(Player, UnitType, Level);
        return;
    }
    if(GetSession().GetUnits().Resurrect(Wizard, Type, GetFortress(Player), ReadOverlandEnchantments()))
    {
        ShowNewHero();
        const int UnitSlot = _units - 1;
        const int Slot = _UNITS[UnitSlot].Hero_Slot;
        if(Player == HUMAN_PLAYER_IDX)
        {
            _players[Player].Heroes[Slot].name.Set(hero_names_table[UnitType].name);
        }
        else
        {
            // A computer player gets him with his old name, and with his level instead of his experience.
            LoadHeroName(Player, UnitType, Slot);
            SetLevel(UnitSlot, Level);
        }
        SetHeroGone(Player, UnitType);
    }
}


void SetHeroGone(int Player, int UnitType)
{
    GetOldHero(Player, UnitType).Level = GoneLevel;
    TakeOverHeroes(ToWizardId(Player));
}


// Original bug: the level is never negative, so nobody is dead. He offers himself again, and Resurrection finds nobody.
void SetHeroLost(int Player, int UnitType, int Level, int Experience, const char * Name)
{
    GetOldHero(Player, UnitType).Level = static_cast<int16_t>(Level);
    if(Player == HUMAN_PLAYER_IDX)
    {
        hero_names_table[UnitType].experience_points = static_cast<int16_t>(Experience);
        stu_strcpy(hero_names_table[UnitType].name, Name);
    }
    TakeOverHeroes(ToWizardId(Player));
}


void ForgetShownHero()
{
    const s_UNIT & Unit = _UNITS[_units - 1];
    _players[Unit.owner_idx].Heroes[Unit.Hero_Slot].unit_idx = ST_UNDEFINED;
    DropLastUnitSlot();
}


int GetLevelOfNewHero(int Player, int UnitType)
{
    return std::clamp<int>(GetOldHero(Player, UnitType).Level, 0, HL_GRANDLORD);
}


void RefuseHero(int Player, int UnitType)
{
    constexpr int MaxLevel = 4;
    const int OldLevel = GetLevelOfNewHero(Player, UnitType);
    const int Level = (OldLevel < MaxLevel) ? (OldLevel + 1) : OldLevel;
    const int Slot = FindFreeHeroSlot(Player);
    LoadHeroName(Player, UnitType, Slot);
    SetHeroLost(Player, UnitType, Level, TBL_Experience[Level], _players[Player].Heroes[Slot].name);
}


void AddAcceptedHero(int Player, int UnitType)
{
    HireHero(Player, UnitType);
    SetHeroGone(Player, UnitType);
    Evict_Weakest_Unit(static_cast<int16_t>(_units - 1));
}


void NameNewHero(IDecisionMaker & Decisions, int Player, int Slot, int UnitType)
{
    auto & Hero = _players[Player].Heroes[Slot];
    const std::string Name = Decisions.NameHero({static_cast<EUnitType>(UnitType), static_cast<const char *>(Hero.name)});
    if(Player == HUMAN_PLAYER_IDX)
    {
        Hero.name.Set(Name.c_str());
        SetHeroName(UnitType, Name.c_str());
    }
}


void SetHeroName(int UnitType, const char * Name)
{
    stu_strcpy(hero_names_table[UnitType].name, Name);
    TakeOverHeroes(ToWizardId(HUMAN_PLAYER_IDX));
}

} // namespace OldGameBridge
