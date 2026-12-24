// What a town is made of, for everyone who shows or plans one

#ifndef GAMEAPI_TOWN_DATA_H
#define GAMEAPI_TOWN_DATA_H

#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "Archive.h"
#include "Buildings.h"
#include "Races.h"
#include "UnitTypes.h"

// Something a town can work on
struct FProduct
{
    enum class EKind
    {
        TradeGoods,         // never finished
        Housing,            // never finished
        Building,
        Unit,
        Repeat,             // only the last in a queue: the unit before it again
        Undecided           // the player has to choose, see ITowns::GetUndecided()
    };

    EKind Kind = EKind::Housing;
    EBuilding Building = EBuilding::None;           // of a Building
    EUnitType Unit = EUnitType::HeroDwarf;          // of a Unit

    static FProduct Make(EBuilding InBuilding) { return FProduct{EKind::Building, InBuilding, EUnitType::HeroDwarf}; }
    static FProduct Make(EUnitType InUnit) { return FProduct{EKind::Unit, EBuilding::None, InUnit}; }

    bool operator==(const FProduct &) const = default;

    void Serialize(FArchive & Archive) { Archive << Kind << Building << Unit; }
};

enum class EBuildingState
{
    NotBuilt,
    Replaced,               // a better one stands there, which does the same and more. For most rules it counts as built.
    Built,
    Removed                 // sold or destroyed in this turn, so nothing can be built there before the next one
};

// What a building or a unit needs from the land of the town
enum class ETownTerrain
{
    None,
    Forest,
    Grass,
    Water,
    Hill
};

struct FBuildingInfo
{
    std::string Name;
    int Cost = 0;
    int Upkeep = 0;                                                     // gold per turn
    std::array<EBuilding, 2> Needs = {EBuilding::None, EBuilding::None};
    ETownTerrain NeedsTerrain = ETownTerrain::None;
    std::optional<EBuilding> Replaces;
};

struct FRaceInfo
{
    std::vector<EBuilding> CannotBuild;
    int PopulationGrowth = 0;
    int OutpostGrowth = 0;                                              // percent
    std::vector<int> Unrest;                                            // tens of percent in the towns of each race under this one. Index: ToIndex(ERace)
};

struct FTownTables
{
    std::vector<FBuildingInfo> Buildings;                               // index: ToIndex(EBuilding)
    std::vector<FRaceInfo> Races;                                       // index: ToIndex(ERace), only races that have towns
    std::vector<int> TaxUnrest;                                         // percent. Index: FWizard::TaxRate
};

#endif // GAMEAPI_TOWN_DATA_H
