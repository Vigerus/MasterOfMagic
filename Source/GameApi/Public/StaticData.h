// Data that never changes during a game: loaded once, const for everyone, and passed to the constructor of whoever needs it.
// Only what the new code uses so far; fields are added when a module needs them.

#ifndef GAMEAPI_STATIC_DATA_H
#define GAMEAPI_STATIC_DATA_H

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "ItemData.h"
#include "Races.h"
#include "Spells.h"
#include "TownData.h"

struct FUnitTypeInfo
{
    ERace Race = ERace::Barbarian;
    int Cost = 0;
    int Upkeep = 0;                 // gold for normal units, mana for fantastic ones
    int Figures = 0;
    int Hits = 0;                   // per figure
    int Moves = 0;                  // in half points
    int Sight = 0;
    int TransportCapacity = 0;      // units it can carry, 0 for everything that is no ship
    int RoadBuilding = 0;           // 0 can not build roads
    int RangedType = 0;             // rat_
    uint32_t MoveFlags = 0;         // MV_
    uint32_t Abilities = 0;         // UA_
    uint32_t Immunities = 0;        // USA_, the first group
    int HeroType = 0;               // ht_, only for heroes
    std::array<EBuilding, 2> Needs = {EBuilding::None, EBuilding::None};    // a town must have, not for heroes
    uint32_t SpellAbilities = 0;    // USA_, the second group: what the unit can cast in battle

    // Only for battles
    int Melee = 0;                  // per figure
    int Ranged = 0;                 // per figure, with RangedType
    int Ammo = 0;
    int ToHit = 0;                  // in tens of percent, on top of 30 %
    int Defense = 0;
    int Resistance = 0;
    uint32_t AttackAttributes = 0;  // Att_
    int SpecialStrength = 0;        // of poison, gazes, touches, Holy Bonus, Resistance to All
};

// Index: ToIndex(EUnitType)
using FUnitTypeTable = std::vector<FUnitTypeInfo>;

// What a hero has at the start of a game, before the random picks
struct FHeroTypeInfo
{
    enum class EPicks
    {
        Warrior,
        Mage,
        Any
    };

    EPicks Picks = EPicks::Any;
    int PickCount = 0;
    uint32_t Abilities = 0;         // HSA_
    int CastingSkill = 0;
    std::array<ESpell, 4> Spells = {};
    std::vector<std::string> Names; // one for each wizard
};

// Index: ToIndex(EUnitType), only the heroes
using FHeroTypeTable = std::vector<FHeroTypeInfo>;

struct FSpellInfo
{
    int Realm = 0;                  // sbr_
    int Category = 0;               // scc_
    int CastingCost = 0;
    std::string Name{};

    // Only for spells that do damage in a battle; garbage for all others
    int Strength = 0;
    uint32_t Immunities = 0;        // USA_, those that help against it
    uint32_t AttackAttributes = 0;  // Att_
};

// Index: ToIndex(ESpell)
using FSpellTable = std::vector<FSpellInfo>;

// All of it
struct FStaticData
{
    FUnitTypeTable UnitTypes;
    FHeroTypeTable HeroTypes;
    FSpellTable Spells;
    FItemTables Items;
    FTownTables Towns;
};

#endif // GAMEAPI_STATIC_DATA_H
