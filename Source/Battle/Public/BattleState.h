// Everything about a battle that decides what happens next

#ifndef BATTLE_BATTLE_STATE_H
#define BATTLE_BATTLE_STATE_H

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "BattleDefs.h"
#include "BattleSquare.h"
#include "GameIds.h"
#include "IBattlePathfinder.h"
#include "HeroDefs.h"
#include "ItemData.h"
#include "OverlandEnchantmentSet.h"
#include "Races.h"
#include "UnitDefs.h"
#include "UnitTypes.h"

using FHeroItems = std::array<std::optional<FItem>, NUM_HERO_ITEMS>;

using FBattleUnitId = TStrongId<struct FBattleUnitIdTag>;      // only in this battle: guards and summoned units are on no map

struct FBattleHero
{
    int Slot = 0;                       // of the wizard
    uint32_t Abilities = 0;             // HSA_
    int CastingSkill = 0;
    FHeroItems Items;

    bool operator==(const FBattleHero &) const = default;
};

// A unit as it comes from the map. Spells that raise the dead change it, too.
struct FBattleUnitSource
{
    FUnitId Id;                         // none for one that only lives in the battle
    FWizardId Owner;                    // none: monsters, or the garrison of an independent town
    EUnitType Type = EUnitType::HeroDwarf;
    int Level = 0;                      // with all bonuses of the map
    int Damage = 0;                     // of all figures together
    int Moves = 0;                      // on the map, in half points: IUnits::GetMoves()
    int Weapons = wq_Normal;            // wq_
    uint8_t Mutations = 0;              // CC_, UM_
    uint32_t Enchantments = 0;          // UE_
    std::optional<FBattleHero> Hero;
    bool bIsSummoned = false;           // vanishes when it dies or the battle is over

    bool operator==(const FBattleUnitSource &) const = default;
};

struct FDamage
{
    int Normal = 0;
    int Drained = 0;                    // most of it from here: comes back as undead
    int Irreversible = 0;               // most of it from here: nothing is left to raise

    int GetTotal() const { return Normal + Drained + Irreversible; }

    bool operator==(const FDamage &) const = default;
};

// How much of a value is a bonus or a penalty, to draw it in gold or grey
struct FValueChange
{
    int Melee = 0;
    int Ranged = 0;
    int Defense = 0;
    int Resistance = 0;
    int Hits = 0;

    bool operator==(const FValueChange &) const = default;
};

// What a unit can do, calculated by BattleValues.h. All numbers are per figure.
struct FBattleValues
{
    int Melee = 0;
    int Ranged = 0;
    int RangedType = rat_NONE;          // rat_. rat_UNDEF: no ammo or mana left
    int Defense = 0;
    int Resistance = 0;
    int Hits = 0;

    // In tens of percent, on top of 30 %
    int ToHit = 0;
    int MeleeToHit = 0;
    int RangedToHit = 0;
    int ToBlock = 0;

    ERace Race = ERace::Barbarian;      // undead and Chaos Channels change it
    int WeaponBonus = 0;                // 0: normal weapons, which do nothing against Weapon Immunity
    int SpecialStrength = 0;            // of gazes, touches, Holy Bonus, Resistance to All
    int PoisonStrength = 0;
    int MaxMana = 0;

    uint32_t MoveFlags = 0;             // MV_
    uint32_t Abilities = 0;             // UA_
    uint32_t Immunities = 0;            // USA_, the first group
    uint32_t SpellAbilities = 0;        // USA_, the second group
    uint32_t Attributes = 0;            // Att_, of the unit type
    uint32_t MeleeAttributes = 0;       // Att_, from items and enchantments
    uint32_t RangedAttributes = 0;      // Att_, from items and enchantments
    uint32_t ItemEnchantments = 0;      // UE_

    FValueChange Bonus;
    FValueChange Penalty;               // as positive numbers

    bool operator==(const FBattleValues &) const = default;
};

enum class EBattleUnitState
{
    Active = bus_Active,
    Recalled = bus_Recalled,
    Fleeing = bus_Fleeing,
    Uninvolved = bus_Uninvolved,        // ships on land and the like
    Dead = bus_Dead,
    Drained = bus_Drained,              // dead, may come back as undead for the winner
    Gone = bus_Gone                     // dead, nothing can raise it
};

struct FBattleUnit
{
    FBattleUnitId Id;
    FBattleUnitSource Source;
    FWizardId Controller;               // not the owner after Possession and the like
    EBattleUnitState State = EBattleUnitState::Active;

    FBattleSquare Square;
    FBattleSquare Target;               // where it goes, strikes or looks

    int Figures = 0;                    // alive
    int FrontDamage = 0;                // of the first figure
    FDamage Damage;                     // of all figures together
    int ExtraHits = 0;                  // per figure, from stealing life

    int MovesLeft = 0;                  // in half points
    int Ammo = 0;
    int Mana = 0;
    int ItemCharges = 0;
    int WebHits = 0;                    // of the web that holds it
    int AttackCount = 0;                // how often it was attacked in this turn. It strikes back worse each time.
    int Confusion = 0;                  // 0: none, or it does nothing; 1: moves anywhere; 2: fights for the other side

    uint32_t Enchantments = 0;          // UE_, cast in this battle
    uint32_t Effects = 0;               // bue_

    FBattleValues Values;

    bool operator==(const FBattleUnit &) const = default;

    uint32_t GetAllEnchantments() const { return Source.Enchantments | Enchantments | Values.ItemEnchantments; }
};

// Enchantments of a whole side, in the order of the original
enum class EBattleEnchantment
{
    TrueLight,
    Darkness,
    WarpReality,
    BlackPrayer,
    Wrack,
    MetalFires,
    Prayer,
    HighPrayer,
    Terror,
    CallLightning,
    CounterMagic,
    MassInvisibility,
    Entangle,
    ManaLeak,
    Blur,
    Count
};

enum class EBattleSide
{
    Attacker,
    Defender
};

constexpr EBattleSide GetOther(EBattleSide Side)
{
    return (Side == EBattleSide::Attacker) ? EBattleSide::Defender : EBattleSide::Attacker;
}

struct FBattleSide
{
    FWizardId Wizard;                   // none: monsters, or an independent town
    int ManaLost = 0;                   // from Mana Leak. Up to the caller, who takes it from the wizard.

    // 0: not active, 1: cast in this battle, 2: from the town, 3: from Eternal Night. Counter Magic: its strength
    std::array<int, static_cast<size_t>(EBattleEnchantment::Count)> Enchantments = {};

    // The best of its units
    int Leadership = 0;
    int HolyBonus = 0;
    int ResistanceToAll = 0;

    // Of all heroes of the wizard, also those who are not here. Index: FBattleHero::Slot.
    // Only for a bug of the original: a hero who fights for the other side gets the moves from the items of the other side's hero in the same slot.
    std::array<FHeroItems, NUM_HERO_SLOTS> HeroItems;

    int Get(EBattleEnchantment Enchantment) const { return Enchantments[static_cast<size_t>(Enchantment)]; }

    bool operator==(const FBattleSide &) const = default;
};

enum class EWallState
{
    None,
    Intact,
    Broken
};

// The squares of a town, with the wall around it
constexpr int BattleTownX = 5;
constexpr int BattleTownY = 10;
constexpr int BattleTownSize = 4;

// What it costs to enter each square, without units, walls and the building in the middle
struct FBattleTerrain
{
    FBattleMoveCosts Ground = {};
    FBattleMoveCosts Air = {};          // also for units that teleport or merge with the ground
    FBattleMoveCosts Water = {};

    bool operator==(const FBattleTerrain &) const = default;
};

struct FBattleField
{
    FBattleTerrain Terrain;
    bool bHasBuildingInMiddle = false;  // a town, a node, a lair ... Nobody can enter its square.
    bool bHasFlyingFortress = false;
    bool bIsTown = false;
    int Node = cnt_UNDEFINED;           // cnt_

    bool bHasWalls = false;             // also when they are broken
    std::array<std::array<EWallState, BattleTownSize>, BattleTownSize> Walls = {};     // [Y][X], from BattleTownX and BattleTownY
    bool bHasWallOfFire = false;
    bool bHasWallOfDarkness = false;
    bool bHasCloudOfShadow = false;
    bool bHasHeavenlyLight = false;

    bool operator==(const FBattleField &) const = default;

    static bool IsInTown(FBattleSquare Square)
    {
        return (Square.X >= BattleTownX) && (Square.X < BattleTownX + BattleTownSize) && (Square.Y >= BattleTownY) && (Square.Y < BattleTownY + BattleTownSize);
    }
};

// What wizards all over the world add
struct FBattleWorld
{
    FOverlandEnchantmentSet Enchantments;
    bool bHasChaosSurge = false;        // Original bug: counts only when the first player keeps it
};

struct FBattleState
{
    int Round = 0;
    EBattleSide ActiveSide = EBattleSide::Defender;
    std::optional<EBattleSide> FledSide;
    int TownDamage = 0;                 // one for each attacker in the town at the start of a round
    FBattleWorld World;
    FBattleField Field;
    std::array<FBattleSide, 2> Sides;   // index: EBattleSide
    std::vector<FBattleUnit> Units;     // the order matters. Dead ones stay.

    const FBattleSide & GetSide(EBattleSide Side) const { return Sides[static_cast<size_t>(Side)]; }
    FBattleSide & GetSide(EBattleSide Side) { return Sides[static_cast<size_t>(Side)]; }
    EBattleSide GetSideOf(const FBattleUnit & Unit) const { return (Unit.Controller == Sides[0].Wizard) ? EBattleSide::Attacker : EBattleSide::Defender; }
};

#endif // BATTLE_BATTLE_STATE_H
