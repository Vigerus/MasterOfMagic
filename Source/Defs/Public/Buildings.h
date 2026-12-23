// What a town can build, and the values that share a field with it

#ifndef DEFS_BUILDINGS_H
#define DEFS_BUILDINGS_H

#include <cstdint>

// Two bytes, as s_CITY.construction
enum class EBuilding : int16_t
{
    // The game chooses what to build
    Auto = -4,

    None = 0,

    // Never finished
    TradeGoods = 1,
    Housing,

    // The same order as bldg_data_table and s_CITY.bldg_status
    Barracks = 3,
    Armory,
    FightersGuild,
    ArmorersGuild,
    WarCollege,
    Smithy,
    Stable,
    AnimistsGuild,
    FantasticStable,
    ShipwrightsGuild,
    Shipyard,
    MaritimeGuild,
    Sawmill,
    Library,
    SagesGuild,
    Oracle,
    AlchemistsGuild,
    University,
    WizardsGuild,
    Shrine,
    Temple,
    Parthenon,
    Cathedral,
    Marketplace,
    Bank,
    MerchantsGuild,
    Granary,
    FarmersMarket,
    ForestersGuild,
    BuildersHall,
    MechaniciansGuild,
    MinersGuild,
    CityWalls,
    Count,

    // Only as the last product in a queue
    Repeat = 99,

    // From here on a product is a unit: FirstUnit + ToIndex(EUnitType)
    FirstUnit = 100,
    ProductCount = 298,

    // In the town view, not in production, these have the same numbers as the first units
    SummoningCircle = 100,
    EarthGate,
    StreamOfLife,
    AstralGate,
    Fortress,
    DarkRituals,
    AltarOfBattle
};

// For table lookups, and for code that still keeps the building in an integer
constexpr int ToIndex(EBuilding building)
{
    return static_cast<int>(building);
}

#endif // DEFS_BUILDINGS_H
