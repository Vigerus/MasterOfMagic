#include "OldGameUnits.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <iterator>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "MOX_DEF.h"

#include "AIDUDES.h"
#include "COMBINIT.h"
#include "Combat.h"
#include "GameEvents.h"
#include "IUnits.h"
#include "LVLMAKE.h"
#include "NEXTTURN.h"
#include "OldGameBridge.h"
#include "OldGameBridgeHelpers.h"
#include "OldGameHeroes.h"
#include "OldGameItems.h"
#include "Spells130.h"
#include "Spells132.h"
#include "STU_GARB.h"
#include "UnitDefs.h"
#include "UnitTypes.h"

using namespace OldGameBridge;

static_assert(sizeof(s_UNIT) == UNIT_RECORD_SIZE);
static_assert(sizeof(s_OWNED_HERO) == 28);

namespace
{

constexpr uint8_t WeaponMask = 0x03;

// Which unit of the module is in which slot of _UNITS. No ID: a dead one, or one that only lives in a battle.
std::array<FUnitId, NUM_UNITS> UnitIds;

IUnits & Module()
{
    return GetSession().GetUnits();
}

bool IsRecalled(const s_UNIT & Old)
{
    return Old.owner_idx > NEUTRAL_PLAYER_IDX;
}

bool IsOnMap(const s_UNIT & Old)
{
    return (Old.owner_idx >= 0) && (Old.owner_idx <= NEUTRAL_PLAYER_IDX) && (Old.wp >= 0) && (Old.wp < NUM_PLANES);
}

FUnit ReadUnit(int Slot)
{
    const s_UNIT & Old = _UNITS[Slot];
    FUnit Unit;
    Unit.Id = UnitIds[static_cast<size_t>(Slot)];
    Unit.Owner = ToWizardId(Old.owner_idx);
    Unit.Type = static_cast<EUnitType>(static_cast<uint8_t>(Old.type));
    Unit.Position = MakePosition(Old.wx, Old.wy, Old.wp);
    Unit.bIsInTower = (Old.in_tower == ST_TRUE);
    Unit.Order = static_cast<EUnitOrder>(static_cast<int>(Old.Status));
    Unit.Destination = FMapSquare{Old.dst_wx, Old.dst_wy};
    Unit.Moves = Old.moves2_max;
    Unit.MovesLeft = Old.moves2;
    Unit.bIsFinished = (Old.Finished == ST_TRUE);
    Unit.bMoveFailed = (Old.Move_Failed == ST_TRUE);
    Unit.Sight = Old.Sight_Range;
    Unit.DrawPriority = Old.Draw_Priority;
    Unit.Level = Old.Level;
    Unit.Experience = Old.XP;
    Unit.Damage = Old.Damage;
    Unit.Weapons = Old.mutations & WeaponMask;
    Unit.Mutations = static_cast<uint8_t>(Old.mutations & ~WeaponMask);
    Unit.Enchantments = Old.enchantments;
    Unit.RoadTurnsLeft = Old.Rd_Constr_Left;
    Unit.RoadStart = FMapSquare{Old.Rd_From_X, Old.Rd_From_Y};
    // A dead hero has no owner any more, and so no gear.
    if((Old.Hero_Slot > ST_UNDEFINED) && (Old.owner_idx >= 0) && (Old.owner_idx <= NEUTRAL_PLAYER_IDX))
    {
        const s_OWNED_HERO & OldGear = _players[Old.owner_idx].Heroes[Old.Hero_Slot];
        FHeroGear Hero;
        Hero.Slot = Old.Hero_Slot;
        Hero.Name = static_cast<const char *>(OldGear.name);
        std::transform(std::begin(OldGear.Items), std::end(OldGear.Items), Hero.Items.begin(), ToItemId);
        Unit.Hero = Hero;
    }
    return Unit;
}

// The one of the module if it is there, otherwise what is in the slot
FUnit GetUnit(int Slot)
{
    const FUnitId Id = ToUnitId(Slot);
    return Id.IsValid() ? *Module().Find(Id) : ReadUnit(Slot);
}

std::vector<FUnit> GetStack(const int16_t * Slots, int Count)
{
    std::vector<FUnit> Stack;
    std::transform(Slots, Slots + Count, std::back_inserter(Stack), GetUnit);
    return Stack;
}

void WriteUnit(const FUnit & Unit, int Slot)
{
    s_UNIT & Old = _UNITS[Slot];
    Old.owner_idx.Refresh(static_cast<int8_t>(ToPlayerIndex(Unit.Owner)));
    Old.type.Refresh(static_cast<uint8_t>(Unit.Type));
    Old.wx.Refresh(static_cast<int8_t>(Unit.Position.Square.X));
    Old.wy.Refresh(static_cast<int8_t>(Unit.Position.Square.Y));
    Old.wp.Refresh(static_cast<int8_t>(Unit.Position.Plane));
    Old.in_tower.Refresh(Unit.bIsInTower ? ST_TRUE : ST_FALSE);
    Old.Status.Refresh(static_cast<int8_t>(Unit.Order));
    Old.dst_wx.Refresh(static_cast<int8_t>(Unit.Destination.X));
    Old.dst_wy.Refresh(static_cast<int8_t>(Unit.Destination.Y));
    Old.moves2_max.Refresh(static_cast<int8_t>(Unit.Moves));
    Old.moves2.Refresh(static_cast<int8_t>(Unit.MovesLeft));
    Old.Finished.Refresh(Unit.bIsFinished ? ST_TRUE : ST_FALSE);
    Old.Move_Failed.Refresh(Unit.bMoveFailed ? ST_TRUE : ST_FALSE);
    Old.Sight_Range.Refresh(static_cast<int8_t>(Unit.Sight));
    Old.Draw_Priority.Refresh(static_cast<int8_t>(Unit.DrawPriority));
    Old.Level.Refresh(static_cast<int8_t>(Unit.Level));
    Old.XP.Refresh(static_cast<int16_t>(Unit.Experience));
    Old.Damage.Refresh(static_cast<int8_t>(Unit.Damage));
    Old.mutations.Refresh(static_cast<int8_t>(Unit.Weapons | Unit.Mutations));
    Old.enchantments.Refresh(Unit.Enchantments);
    Old.Rd_Constr_Left.Refresh(static_cast<int8_t>(Unit.RoadTurnsLeft));
    Old.Rd_From_X.Refresh(static_cast<int8_t>(Unit.RoadStart.X));
    Old.Rd_From_Y.Refresh(static_cast<int8_t>(Unit.RoadStart.Y));
    Old.Hero_Slot.Refresh(ST_UNDEFINED);
    if(Unit.Hero)
    {
        Old.Hero_Slot.Refresh(static_cast<int8_t>(Unit.Hero->Slot));
        s_OWNED_HERO & OldGear = _players[Old.owner_idx].Heroes[Unit.Hero->Slot];
        OldGear.unit_idx.Refresh(static_cast<int16_t>(Slot));
        OldGear.name.Refresh(Unit.Hero->Name.c_str());
        for(size_t Index = 0; Index < Unit.Hero->Items.size(); Index++)
        {
            OldGear.Items[Index].Refresh(ToItemSlot(Unit.Hero->Items[Index]));
        }
        Hero_Slot_Types(Old.type, OldGear.Item_Slots);
    }
}

FNewUnit Describe(EUnitType Type, int Player, int X, int Y, int Plane)
{
    FNewUnit NewUnit;
    NewUnit.Type = Type;
    NewUnit.Owner = ToWizardId(Player);
    NewUnit.Position = MakePosition(X, Y, Plane);
    return NewUnit;
}

void AddNewUnit(const FNewUnit & NewUnit)
{
    FUnit Unit = Module().Make(NewUnit, ReadOverlandEnchantments());
    // The original keeps what an earlier unit had there, and saves it.
    Unit.RoadStart = FMapSquare{_UNITS[_units].Rd_From_X, _UNITS[_units].Rd_From_Y};
    WriteUnit(Unit, _units);
    AddUnitSlot();
}

// As KillUnit() leaves it, until Delete_Dead_Units()
void ShowDeath(int Slot)
{
    s_UNIT & Old = _UNITS[Slot];
    if(Old.Hero_Slot > ST_UNDEFINED)
    {
        s_OWNED_HERO & OldGear = _players[Old.owner_idx].Heroes[Old.Hero_Slot];
        OldGear.unit_idx.Refresh(ST_UNDEFINED);
        for(TOldUnitField<int16_t> & Item : OldGear.Items)
        {
            Item.Refresh(ST_UNDEFINED);
        }
    }
    Old.Finished.Refresh(ST_TRUE);
    Old.owner_idx.Refresh(ST_UNDEFINED);
    Old.wp.Refresh(ST_UNDEFINED);
}

// The old code has changed this slot.
void TellModule(int Slot)
{
    const s_UNIT & Old = _UNITS[Slot];
    FUnitId & Id = UnitIds[static_cast<size_t>(Slot)];
    if(IsRecalled(Old))
    {
        return;
    }
    if(!IsOnMap(Old))
    {
        if(Id.IsValid())
        {
            Module().Forget(std::exchange(Id, FUnitId()));
        }
    }
    else if(Id.IsValid())
    {
        Module().Overwrite(ReadUnit(Slot));
    }
    else
    {
        Id = Module().Adopt(ReadUnit(Slot));
    }
}

template<typename T>
std::optional<size_t> FindOffset(const void * Field, const T * Table, size_t Count)
{
    const std::less<const void *> IsBefore;
    if((Table == nullptr) || IsBefore(Field, Table) || !IsBefore(Field, Table + Count))
    {
        return std::nullopt;
    }
    return static_cast<size_t>(static_cast<const char *>(Field) - reinterpret_cast<const char *>(Table));
}

// Random numbers are used up unit by unit, and the original goes by slots. The module can have another order.
void SortModuleBySlots()
{
    assert(std::all_of(_UNITS, _UNITS + _units, IsOnMap) && "the original would also roll for the dead and the recalled");
    Module().TakeOver(ReadUnits());
}

// The module is in the middle of Train() and the slot is not refreshed. Only the damage can be older there, which does not matter here.
bool ResistsStasis(FUnitId Unit)
{
    s_BATTLE_UNIT BattleUnit = {};
    Load_Battle_Unit(ToUnitSlot(Unit), &BattleUnit);
    return Combat_Resistance_Check(BattleUnit, -5, sbr_Sorcery) == 0;
}

// Those with units the module finds itself.
std::array<bool, NUM_PLANES> FindPlanesWithTownOrTower(int Player)
{
    std::array<bool, NUM_PLANES> bHasPlace = {};
    for(int City = 0; City < _cities; City++)
    {
        if(_CITIES[City].owner_idx == Player)
        {
            bHasPlace[(_CITIES[City].wp == ARCANUS_PLANE) ? ARCANUS_PLANE : MYRROR_PLANE] = true;
        }
    }
    if(std::any_of(_TOWERS, _TOWERS + NUM_TOWERS, [Player](const auto & Tower) { return Tower.owner_idx == Player; }))
    {
        bHasPlace.fill(true);
    }
    return bHasPlace;
}

// Opens its window while the module goes through its units, so nothing in there may create or remove one.
// The window wants the old level and adds 1 itself, also when the hero has reached more.
void ShowNewLevel(const FGameEvent & Event)
{
    const FHeroReachedLevel * Reached = std::get_if<FHeroReachedLevel>(&Event);
    if((Reached == nullptr) || (ToPlayerIndex(Reached->Wizard) != HUMAN_PLAYER_IDX))
    {
        return;
    }
    const int16_t Slot = ToUnitSlot(Reached->Hero);
    const int8_t OldLevel = _UNITS[Slot].Level;
    // Before the first write, which sends the whole slot to the module, with the old experience if it still has that.
    RefreshUnits();
    _UNITS[Slot].Level = OldLevel;
    Hero_LevelUp_Popup(Slot);
    _UNITS[Slot].Level = static_cast<int8_t>(Reached->Level);
}

} // namespace


void OnOldUnitChanged(const void * Field)
{
    if(!HasSession())
    {
        return;
    }
    if(const std::optional<size_t> Unit = FindOffset(Field, _UNITS, static_cast<size_t>(_units)))
    {
        TellModule(static_cast<int>(*Unit / sizeof(s_UNIT)));
    }
    else if(const std::optional<size_t> Wizard = FindOffset(Field, _players, NUM_PLAYERS))
    {
        const auto & Heroes = _players[*Wizard / sizeof(s_WIZARD)].Heroes;
        if(const std::optional<size_t> Hero = FindOffset(Field, Heroes, NUM_HERO_SLOTS))
        {
            const int Slot = Heroes[*Hero / sizeof(s_OWNED_HERO)].unit_idx;
            if((Slot >= 0) && (Slot < _units))
            {
                TellModule(Slot);
            }
        }
    }
    // Anything else is a copy, or a slot that is still being filled.
}


bool OldGameBridge::AreUnitsInStep()
{
    int Count = 0;
    for(int Slot = 0; Slot < _units; Slot++)
    {
        const FUnitId Id = UnitIds[static_cast<size_t>(Slot)];
        const FUnit * Unit = Module().Find(Id);
        if(IsRecalled(_UNITS[Slot]))
        {
            Count += (Unit != nullptr) ? 1 : 0;
            continue;
        }
        if((Unit != nullptr) != IsOnMap(_UNITS[Slot]))
        {
            return false;
        }
        if(Unit != nullptr)
        {
            Count++;
            if(!(*Unit == ReadUnit(Slot)))
            {
                return false;
            }
        }
    }
    return Count == static_cast<int>(Module().GetAll().size());
}


void OldGameBridge::AddUnitSlot()
{
    assert(_units < NUM_UNITS);
    UnitIds[static_cast<size_t>(_units)] = FUnitId();
    _units_writable++;
    TellModule(_units - 1);
}


void OldGameBridge::DropLastUnitSlot()
{
    RemoveUnitSlot(_units - 1);
}


void OldGameBridge::RemoveUnitSlot(int Slot)
{
    assert((Slot >= 0) && (Slot < _units));
    const auto Removed = UnitIds.begin() + Slot;
    if(Removed->IsValid())
    {
        Module().Forget(*Removed);
    }
    const size_t Behind = static_cast<size_t>(_units - 1 - Slot);
    std::copy(Removed + 1, Removed + 1 + static_cast<std::ptrdiff_t>(Behind), Removed);
    std::memmove(static_cast<void *>(_UNITS + Slot), _UNITS + Slot + 1, Behind * sizeof(s_UNIT));
    _units_writable--;
    UnitIds[static_cast<size_t>(_units)] = FUnitId();
}


bool OldGameBridge::HasRoomForUnit(int Player)
{
    constexpr int LimitForComputer = 950;
    constexpr int LimitForAll = 980;
    return _units <= ((Player == HUMAN_PLAYER_IDX) ? LimitForAll : LimitForComputer);
}


bool OldGameBridge::CreateUnit(EUnitType Type, int Player, int X, int Y, int Plane, int Experience)
{
    if(!HasRoomForUnit(Player))
    {
        return false;
    }
    FNewUnit NewUnit = Describe(Type, Player, X, Y, Plane);
    NewUnit.Experience = Experience;
    AddNewUnit(NewUnit);
    return true;
}


bool OldGameBridge::CreateUnitWithoutLimit(EUnitType Type, int Player, int X, int Y, int Plane)
{
    if(_units >= MAX_UNIT_COUNT)
    {
        return false;
    }
    AddNewUnit(Describe(Type, Player, X, Y, Plane));
    return true;
}


bool OldGameBridge::CreateUnitFromTown(EUnitType Type, int Player, int X, int Y, int Plane, int Experience, int Weapons)
{
    if(!HasRoomForUnit(Player))
    {
        return false;
    }
    FNewUnit NewUnit = Describe(Type, Player, X, Y, Plane);
    NewUnit.Experience = Experience;
    NewUnit.Weapons = Weapons;
    NewUnit.bIsFromTown = true;
    AddNewUnit(NewUnit);
    return true;
}


void OldGameBridge::KillUnit(int Slot, EUnitLoss Loss)
{
    s_UNIT & Old = _UNITS[Slot];
    if(Old.owner_idx == ST_UNDEFINED)
    {
        return;
    }
    FUnitId & Id = UnitIds[static_cast<size_t>(Slot)];
    if(IsRecalled(Old) && Id.IsValid())
    {
        // The gear of a hero is with his wizard, and only the module knows who that is.
        Old.owner_idx = static_cast<int8_t>(ToPlayerIndex(Module().Find(Id)->Owner));
    }
    const int Player = Old.owner_idx;
    FUnit Unit = GetUnit(Slot);
    Module().UpdateBaseLevel(Unit);
    Old.Level.Refresh(static_cast<int8_t>(Unit.Level));
    Old.XP.Refresh(static_cast<int16_t>(Unit.Experience));

    const bool bIsHero = (Old.Hero_Slot > ST_UNDEFINED);
    const bool bIsChosen = (Unit.Type == EUnitType::HeroChosen);
    if(bIsHero && ((Loss == EUnitLoss::Dismissed) || bIsChosen))
    {
        for(TOldUnitField<int16_t> & Item : _players[Player].Heroes[Old.Hero_Slot].Items)
        {
            // Original bug: some spells leave 0 here instead of -1, and somebody else loses that item.
            RemoveItem(Item);
            Item = ST_UNDEFINED;        // tells the module, which would remove it again
        }
    }
    if(Id.IsValid())
    {
        Module().Remove(std::exchange(Id, FUnitId()), Loss);
    }
    ShowDeath(Slot);
    if(!bIsHero)
    {
        return;
    }
    if((Loss == EUnitLoss::Destroyed) && !bIsChosen)
    {
        SetHeroGone(Player, Old.type);
    }
    else
    {
        SetHeroLost(Player, Old.type, Old.Level, Old.XP, _players[Player].Heroes[Old.Hero_Slot].name);
    }
}


int16_t OldGameBridge::FindWeakestOfTooMany(int Slot)
{
    const s_UNIT & Unit = _UNITS[Slot];
    std::vector<int16_t> Slots;
    for(int16_t Other = 0; Other < _units; Other++)
    {
        const s_UNIT & Old = _UNITS[Other];
        if((Old.wx == Unit.wx) && (Old.wy == Unit.wy) && (Old.wp == Unit.wp) && (Old.owner_idx != ST_UNDEFINED))
        {
            Slots.push_back(Other);
        }
    }
    if(Slots.size() <= MAX_STACK)
    {
        return ST_UNDEFINED;
    }
    return Slots[Module().FindWeakest(GetStack(Slots.data(), static_cast<int>(Slots.size())))];
}


int16_t OldGameBridge::GetUnitGoldUpkeep(int Slot)
{
    return static_cast<int16_t>(Module().GetGoldUpkeep(GetUnit(Slot)));
}


int16_t OldGameBridge::GetUnitManaUpkeep(int Slot)
{
    return static_cast<int16_t>(Module().GetManaUpkeep(GetUnit(Slot)));
}


int16_t OldGameBridge::GetUnitMoves(int Slot)
{
    return static_cast<int16_t>(Module().GetMoves(GetUnit(Slot), ReadOverlandEnchantments()));
}


int16_t OldGameBridge::GetUnitMaxHits(int Slot)
{
    return static_cast<int16_t>(Module().GetMaxHits(GetUnit(Slot), ReadOverlandEnchantments()));
}


void OldGameBridge::GetStackMoveFlags(const int16_t * Slots, int Count, int16_t * Flags)
{
    FMoveAbilities Abilities = Module().GetStackMoves(GetStack(Slots, Count)).Abilities;
    if(Count == 0)
    {
        // Original bug: nobody can cross forests and mountains, and sail.
        Abilities.bForester = true;
        Abilities.bMountaineer = true;
        Abilities.bSailing = true;
    }
    const auto ToFlag = [](bool bCan) { return static_cast<int16_t>(bCan ? ST_TRUE : ST_FALSE); };
    Flags[MM_CAVALRY] = ST_FALSE;
    Flags[MM_FORESTER] = ToFlag(Abilities.bForester);
    Flags[MM_MOUNTAINEER] = ToFlag(Abilities.bMountaineer);
    Flags[MM_SWIMMING] = ToFlag(Abilities.bSwimming);
    Flags[MM_SAILING] = ToFlag(Abilities.bSailing);
    Flags[MM_FLYING] = ToFlag(Abilities.bFlying);
}


int16_t OldGameBridge::GetStackMovesLeft(const int16_t * Slots, int Count)
{
    return static_cast<int16_t>(Module().GetStackMoves(GetStack(Slots, Count)).MovesLeft);
}


int16_t OldGameBridge::FindBoatRiders(const int16_t * Slots, int Count, int16_t * Riders)
{
    const std::vector<size_t> Positions = Module().FindBoatRiders(GetStack(Slots, Count));
    std::transform(Positions.begin(), Positions.end(), Riders, [Slots](size_t Position) { return Slots[Position]; });
    return static_cast<int16_t>(Positions.size());
}


void OldGameBridge::UpdateUnitLevel(int Slot)
{
    FUnit Unit = GetUnit(Slot);
    Module().UpdateLevel(Unit, ReadOverlandEnchantments());
    s_UNIT & Old = _UNITS[Slot];
    Old.XP = static_cast<int16_t>(Unit.Experience);
    Old.enchantments = Unit.Enchantments;
    Old.Level = static_cast<int8_t>(Unit.Level);
}


void OldGameBridge::ApplyChaosChannels(int Slot)
{
    FUnit Unit = GetUnit(Slot);
    Module().ApplyChaosChannels(Unit);
    _UNITS[Slot].mutations = static_cast<int8_t>(Unit.Weapons | Unit.Mutations);
}


void OldGameBridge::TrainUnits()
{
    SortModuleBySlots();
    const FDelegateHandle Windows = GetSession().GetEvents().Add(ShowNewLevel);
    Module().Train(ReadOverlandEnchantments(), ReadTimeStop(), ResistsStasis);
    RefreshUnits();
}


void OldGameBridge::HealUnits()
{
    SortModuleBySlots();
    Module().Heal(ReadOverlandEnchantments(), ReadTimeStop(), ReadGarrisonedTowns());
    RefreshUnits();
}


void OldGameBridge::RefreshUnitMoves()
{
    Module().RefreshMoves(ReadOverlandEnchantments());
    RefreshUnits();
}


std::optional<FMercenaryOffer> OldGameBridge::RollMercenaries(int Player)
{
    FMercenaryInput Input;
    Input.Wizard = ToWizardId(Player);
    Input.bHasPlace = FindPlanesWithTownOrTower(Player);
    Input.Turn = _turn;
    Input.Fame = GetFame(Player);
    Input.LeftoverCost = Stack_Garbage();       // always, because the garbage has a sequence of its own
    std::optional<FMercenaryOffer> Offer = Module().RollMercenaries(Input);

    const s_WIZARD & Wizard = _players[Player];
    // Original bug: Charismatic comes after the look at the gold.
    if(!Offer || (Wizard.gold_reserve < Offer->Cost))
    {
        return std::nullopt;
    }
    if(Wizard.charismatic != 0)
    {
        Offer->Cost /= 2;
    }
    const bool bIsPerson = (Player == HUMAN_PLAYER_IDX);
    if(!bIsPerson && (AI_Accept_Mercenaries(static_cast<int16_t>(Player), static_cast<int16_t>(Offer->Cost)) == ST_FALSE))
    {
        return std::nullopt;
    }
    return Offer;
}


int16_t OldGameBridge::GetFame(int Player)
{
    const bool bIsWizard = (Player >= 0) && (Player < _num_players);
    return static_cast<int16_t>(bIsWizard ? Module().GetFame(ToWizardId(Player), ReadOverlandEnchantments()) : 0);
}


int16_t OldGameBridge::GetArmyGoldUpkeep(int Player)
{
    return static_cast<int16_t>(std::max(GetArmyGoldUpkeepBeforeFame(Player) - GetFame(Player), 0));
}


int16_t OldGameBridge::GetArmyGoldUpkeepBeforeFame(int Player)
{
    return static_cast<int16_t>(Module().GetTotals(ToWizardId(Player)).GoldUpkeep);
}


int16_t OldGameBridge::GetArmyManaUpkeep(int Player)
{
    return static_cast<int16_t>(Module().GetTotals(ToWizardId(Player)).ManaUpkeep);
}


int16_t OldGameBridge::GetArmyFoodUpkeep(int Player)
{
    return static_cast<int16_t>(Module().GetTotals(ToWizardId(Player)).NormalUnits);
}


FUnitId OldGameBridge::ToUnitId(int Slot)
{
    const bool bIsUnit = (Slot >= 0) && (Slot < _units);
    return bIsUnit ? UnitIds[static_cast<size_t>(Slot)] : FUnitId();
}


int16_t OldGameBridge::ToUnitSlot(FUnitId Unit)
{
    const auto End = UnitIds.begin() + _units;
    const auto Found = std::find(UnitIds.begin(), End, Unit);
    const bool bIsThere = Unit.IsValid() && (Found != End);
    return static_cast<int16_t>(bIsThere ? std::distance(UnitIds.begin(), Found) : ST_UNDEFINED);
}


void OldGameBridge::TakeOverUnits()
{
    UnitIds = {};
    for(int Slot = 0; Slot < _units; Slot++)
    {
        if(IsOnMap(_UNITS[Slot]))
        {
            UnitIds[static_cast<size_t>(Slot)] = FUnitId(static_cast<uint32_t>(Slot + 1));
        }
    }
    Module().TakeOver(ReadUnits());

    // The computer players have it easier
    const int Percent = (_difficulty == god_Impossible) ? 50 : ((_difficulty == god_Hard) ? 75 : 100);
    for(const FWizardId Wizard : GetWizards().GetAll())
    {
        Module().SetUpkeepPercent(Wizard, (ToPlayerIndex(Wizard) == HUMAN_PLAYER_IDX) ? 100 : Percent);
    }
    Module().SetUpkeepPercent(ToWizardId(NEUTRAL_PLAYER_IDX), Percent);
}


void OldGameBridge::RefreshUnits()
{
    for(int Slot = 0; Slot < _units; Slot++)
    {
        FUnitId & Id = UnitIds[static_cast<size_t>(Slot)];
        if(!Id.IsValid())
        {
            continue;
        }
        const FUnit * Unit = Module().Find(Id);
        if(IsRecalled(_UNITS[Slot]))
        {
            // The module gets it again with its owner, at the end of the battle.
            Id = (Unit != nullptr) ? Id : FUnitId();
            continue;
        }
        if(Unit == nullptr)
        {
            Id = FUnitId();
            ShowDeath(Slot);
        }
        else if(!(*Unit == ReadUnit(Slot)))
        {
            WriteUnit(*Unit, Slot);
        }
    }
    for(const FUnitId Id : Module().GetAll())
    {
        if(ToUnitSlot(Id) == ST_UNDEFINED)
        {
            assert(_units < NUM_UNITS);
            _units_writable++;
            UnitIds[static_cast<size_t>(_units - 1)] = Id;
            WriteUnit(*Module().Find(Id), _units - 1);
        }
    }
}


std::vector<FUnit> OldGameBridge::ReadUnits()
{
    std::vector<FUnit> Units;
    for(int Slot = 0; Slot < _units; Slot++)
    {
        if(IsOnMap(_UNITS[Slot]))
        {
            Units.push_back(ReadUnit(Slot));
        }
    }
    return Units;
}


void OldGameBridge::WriteUnits(const std::vector<FUnit> & Units)
{
    assert(Units.size() <= MAX_UNIT_COUNT);
    for(int Player = 0; Player < NEUTRAL_PLAYER_IDX; Player++)
    {
        for(s_OWNED_HERO & OldGear : _players[Player].Heroes)
        {
            OldGear.unit_idx.Refresh(ST_UNDEFINED);
        }
    }
    UnitIds = {};
    _units_writable = static_cast<int16_t>(Units.size());
    for(size_t Slot = 0; Slot < Units.size(); Slot++)
    {
        UnitIds[Slot] = Units[Slot].Id;
        WriteUnit(Units[Slot], static_cast<int>(Slot));
    }
}
