#ifndef UNITS_I_UNITS_H
#define UNITS_I_UNITS_H

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "GameEvents.h"
#include "GameIds.h"
#include "HeroDefs.h"
#include "HeroRoster.h"
#include "HeroUtils.h"
#include "IMapPathfinder.h"
#include "MapPosition.h"
#include "OverlandEnchantmentSet.h"
#include "StaticData.h"
#include "UnitDefs.h"
#include "UnitTypes.h"

class IItems;
class IRandom;
class IWizards;

// The values of the original, us_. Those after Settle are only used by its computer players.
enum class EUnitOrder
{
    None = us_Ready,
    Patrol = us_Patrol,
    BuildRoad = us_BuildRoad,
    GoTo = us_GOTO,
    ReachedDestination = us_ReachedDest,
    Wait = us_Wait,
    Casting = us_Casting,
    Purify = us_Purify,
    Meld = us_Meld,
    Settle = us_Settle,
    Ferry = us_Ferry,
    Attack = us_Move,
    PurifyDone = us_PurifyDone
};

// Only for a hero in service
struct FHeroGear
{
    int Slot = 0;                                   // of the wizard, 0 to NUM_HERO_SLOTS - 1. The original goes through them in this order.
    std::string Name;
    std::array<FItemId, NUM_HERO_ITEMS> Items = {}; // see GetItemSlots()

    bool operator==(const FHeroGear &) const = default;

    void Serialize(FArchive & Archive);
};

struct FUnit
{
    FUnitId Id;
    FWizardId Owner;                    // none: monsters, or the garrison of an independent town
    EUnitType Type = EUnitType::HeroDwarf;

    FMapPosition Position;
    bool bIsInTower = false;            // on both planes at once

    EUnitOrder Order = EUnitOrder::None;
    FMapSquare Destination;             // of GoTo and Attack. Purify counts its progress in X.
    int Moves = 0;                      // per turn, in half points, as of the start of the turn
    int MovesLeft = 0;                  // in half points
    bool bIsFinished = false;           // does nothing more in this turn
    bool bMoveFailed = false;           // the AI of the original needs a new path
    int Sight = 0;
    int DrawPriority = 0;               // which unit of a stack is on top

    int Level = 0;                      // with all bonuses, as of the start of the turn
    int Experience = 0;
    int Damage = 0;                     // of all figures together

    int Weapons = wq_Normal;            // wq_
    uint8_t Mutations = 0;              // CC_, UM_, C_STASIS
    uint32_t Enchantments = 0;          // UE_

    int RoadTurnsLeft = -1;             // -1: builds no road
    FMapSquare RoadStart;

    std::optional<FHeroGear> Hero;

    bool operator==(const FUnit &) const = default;

    void Serialize(FArchive & Archive);
};

struct FNewUnit
{
    EUnitType Type = EUnitType::HeroDwarf;
    FWizardId Owner;
    FMapPosition Position;
    int Experience = 0;
    int Weapons = wq_Normal;            // wq_, from the town
    bool bIsFromTown = false;           // for Alchemy, Chaos Surge, and the bonuses to the level also without experience
    std::optional<int> Level;           // for mercenaries, as it is. Otherwise it follows from the experience.
    int Limit = 980;                    // no unit when there are more than this already. The original gives its computer players 950.
};

enum class EUnitLoss
{
    Killed,             // items of a hero stay in the game, so take them before
    Dismissed,          // items of a hero are lost
    Destroyed           // as killed, and a hero does not come back
};

// What all units of a wizard cost and give per turn
struct FArmyTotals
{
    int GoldUpkeep = 0;         // before fame is taken off
    int ManaUpkeep = 0;
    int NormalUnits = 0;        // that eat
    int NobleHeroes = 0;
    int SageResearch = 0;
    int HeroFame = 0;
};

// How units move together
struct FStackMoves
{
    FMoveAbilities Abilities;
    int MovesLeft = 0;          // in half points: that of the slowest, or of the ship or wind walker that carries all
};

// For Heal()
struct FGarrisonedTown
{
    FWizardId Owner;
    FMapPosition Position;
    bool bHasAnimistsGuild = false;
};

// For RollMercenaries()
struct FMercenaryInput
{
    FWizardId Wizard;
    std::array<bool, NUM_PLANES> bHasPlace = {};    // the wizard has a town or a tower there. Index: EPlane
    int Turn = 0;
    int Fame = 0;                                   // see GetFame()
    int LeftoverCost = 0;                           // Original bug: the first cost is compared with whatever was in memory.
};

struct FMercenaryOffer
{
    EUnitType Type = EUnitType::HeroDwarf;
    int Count = 0;
    int Level = 0;                                  // UL_
    int Cost = 0;                                   // for all together

    bool operator==(const FMercenaryOffer &) const = default;
};

// All units on the map. A stack is nothing of its own, only the units on one square.
//
// Overland enchantments belong to Spells, which comes after this module. So they are passed in where they matter.
class IUnits
{
public:
    virtual ~IUnits() = default;

    // None when there are too many units already. The new unit has no moves left in this turn.
    virtual std::optional<FUnitId> Create(const FNewUnit & Unit, const FOverlandEnchantmentSet & Enchantments) = 0;
    // The same unit without an ID and without looking at the limits. It is not added, for one that only lives in a battle.
    virtual FUnit Make(const FNewUnit & Unit, const FOverlandEnchantmentSet & Enchantments) = 0;
    // The unit is gone at once, and its ID is no longer found.
    virtual void Remove(FUnitId Unit, EUnitLoss Loss) = 0;

    // None when it is not there (any more). Do not keep the pointer.
    virtual const FUnit * Find(FUnitId Unit) const = 0;
    // In the order they were created
    virtual std::vector<FUnitId> GetAll() const = 0;
    virtual int GetCount() const = 0;                                                   // for the limits. The old code also counts the dead of this turn.
    virtual std::vector<FUnitId> GetAt(FMapPosition Position) const = 0;                // units in a tower are on both planes
    virtual int CountAt(FMapPosition Position, FWizardId Wizard) const = 0;

    // What the other modules do to a unit
    virtual void SetOwner(FUnitId Unit, FWizardId Owner) = 0;      // not for heroes
    virtual void SetPosition(FUnitId Unit, FMapPosition Position, bool bIsInTower) = 0;
    virtual void SetOrder(FUnitId Unit, EUnitOrder Order, FMapSquare Destination) = 0;
    virtual void SetMovesLeft(FUnitId Unit, int MovesLeft) = 0;
    virtual void SetFinished(FUnitId Unit, bool bIsFinished) = 0;
    virtual void SetRoad(FUnitId Unit, int TurnsLeft, FMapSquare Start) = 0;
    virtual void SetDamage(FUnitId Unit, int Damage) = 0;
    virtual void SetEnchantments(FUnitId Unit, uint32_t UnitEnchantments) = 0;
    virtual void SetMutations(FUnitId Unit, uint8_t Mutations) = 0;
    virtual void ApplyChaosChannels(FUnitId Unit) = 0;      // one of the three mutations at random
    virtual void ApplyChaosChannels(FUnit & Unit) = 0;      // for one that is not in the module
    // The level stays until UpdateLevel() or Train(), as in the original.
    virtual void AddExperience(FUnitId Unit, int Experience) = 0;
    virtual void UpdateLevel(FUnitId Unit, const FOverlandEnchantmentSet & Enchantments) = 0;
    virtual void UpdateLevel(FUnit & Unit, const FOverlandEnchantmentSet & Enchantments) const = 0;     // for one that is not in the module
    // The level without Warlord, Crusade and Heroism, and experience only up to the limit. That is what stays of a lost unit.
    virtual void UpdateBaseLevel(FUnit & Unit) const = 0;

    // For the computer players of the original, and for the map
    virtual void SetMoveFailed(FUnitId Unit, bool bMoveFailed) = 0;
    virtual void SetDrawPriority(FUnitId Unit, int DrawPriority) = 0;

    // Values that follow from the data
    virtual FArmyTotals GetTotals(FWizardId Wizard) const = 0;
    virtual int GetGoldUpkeep(FUnitId Unit) const = 0;
    virtual int GetManaUpkeep(FUnitId Unit) const = 0;
    virtual int GetMoves(FUnitId Unit, const FOverlandEnchantmentSet & Enchantments) const = 0;     // per turn, in half points
    virtual int GetMaxHits(FUnitId Unit, const FOverlandEnchantmentSet & Enchantments) const = 0;   // per figure
    // The same for a unit that is not in the module, because it only lives in a battle
    virtual int GetGoldUpkeep(const FUnit & Unit) const = 0;
    virtual int GetManaUpkeep(const FUnit & Unit) const = 0;
    virtual int GetMoves(const FUnit & Unit, const FOverlandEnchantmentSet & Enchantments) const = 0;
    virtual int GetMaxHits(const FUnit & Unit, const FOverlandEnchantmentSet & Enchantments) const = 0;
    virtual int GetFame(FWizardId Wizard, const FOverlandEnchantmentSet & Enchantments) const = 0;  // of the wizard, the heroes and Just Cause
    virtual FStackMoves GetStackMoves(const std::vector<FUnitId> & Stack) const = 0;
    // The units of the stack that need a ship on water. 0 with a wind walker, who carries them.
    virtual std::vector<FUnitId> GetBoatRiders(const std::vector<FUnitId> & Stack) const = 0;
    // The same for units that may not be in the module any more. The riders are positions in the stack, in its order.
    virtual FStackMoves GetStackMoves(const std::vector<FUnit> & Stack) const = 0;
    virtual std::vector<size_t> FindBoatRiders(const std::vector<FUnit> & Stack) const = 0;
    // The unit that has to go when a new one was created on a full square. None when there is room.
    virtual std::optional<FUnitId> FindWeakestOfTooMany(FMapPosition Position) const = 0;
    // The position of the weakest, however many there are. The last one when several are worth the same. Not for an empty stack.
    virtual size_t FindWeakest(const std::vector<FUnit> & Stack) const = 0;

    // An empty one for a wizard who is not known
    virtual const FHeroRoster & GetHeroes(FWizardId Wizard) const = 0;
    // For a new game, and for the old code
    virtual void SetHeroes(FWizardId Wizard, FHeroRoster Heroes) = 0;
    virtual std::optional<EUnitType> PickHero(FWizardId Wizard, EHeroClass Class, std::optional<int> Fame) = 0;     // see HeroUtils::PickRandom()

    // Heroes in service. Position: the fortress, or where the hero was found.
    virtual bool HasFreeHeroSlot(FWizardId Wizard) const = 0;
    virtual std::optional<int> FindFreeHeroSlot(FWizardId Wizard) const = 0;        // the first one, which the next hero gets
    // They can move at once. Hire() needs a candidate and takes his level, Resurrect() needs a dead one and takes his experience.
    // None when there is no free slot or there are too many units.
    virtual std::optional<FUnitId> Hire(FWizardId Wizard, EUnitType Hero, FMapPosition Position) = 0;
    virtual std::optional<FUnitId> Resurrect(FWizardId Wizard, EUnitType Hero, FMapPosition Position, const FOverlandEnchantmentSet & Enchantments) = 0;
    virtual void SetHeroName(FUnitId Hero, const std::string & Name) = 0;
    virtual void SetHeroItem(FUnitId Hero, int Slot, FItemId Item) = 0;             // no ID: empties the slot
    // A prisoner costs nothing.
    virtual std::optional<EUnitType> PickPrisoner(FWizardId Wizard) = 0;
    virtual void AddPrisoner(FWizardId Wizard, EUnitType Hero, FMapPosition Position) = 0;

    virtual std::optional<FMercenaryOffer> RollMercenaries(const FMercenaryInput & Input) = 0;

    // The parts of a turn. TimeStop: only the units of this wizard, or all when there is none.
    virtual void RefreshMoves(const FOverlandEnchantmentSet & Enchantments) = 0;
    virtual void Train(const FOverlandEnchantmentSet & Enchantments, FWizardId TimeStop, const std::function<bool(FUnitId)> & ResistsStasis) = 0;
    virtual void Heal(const FOverlandEnchantmentSet & Enchantments, FWizardId TimeStop, const std::vector<FGarrisonedTown> & Towns) = 0;

    // Deprecated, a bonus of the original AI: its units cost only this much of the normal gold. 100 for everyone else.
    virtual void SetUpkeepPercent(FWizardId Wizard, int Percent) = 0;

    // Only for the old code: all units after loading or starting a game, and one whose data was written directly.
    virtual void TakeOver(std::vector<FUnit> Units) = 0;
    virtual void Overwrite(const FUnit & Unit) = 0;
    // Without what Create() and Remove() do besides. The ID is new, whatever the unit has.
    virtual FUnitId Adopt(const FUnit & Unit) = 0;
    virtual void Forget(FUnitId Unit) = 0;

    virtual void Serialize(FArchive & Archive) = 0;
};

// The tables must live as long as the result. Units: to start with, for games of the old code and for tests.
std::unique_ptr<IUnits> CreateUnits(const FUnitTypeTable & UnitTypes, IWizards & Wizards, IItems & Items, IRandom & Random,
    FIdGenerator & Ids, FGameEvents & Events, std::vector<FUnit> Units = {});

#endif // UNITS_I_UNITS_H
