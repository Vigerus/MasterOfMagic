#ifndef TOWNS_I_TOWN_MAP_H
#define TOWNS_I_TOWN_MAP_H

#include <vector>

#include "MapPosition.h"
#include "TownData.h"

// What a town gets from a square, without what the town itself makes of it. When towns share the square, this is what it gives before
// it is shared: the module halves it.
struct FTownSquare
{
    int FoodHalves = 0;
    int ProductionPercent = 0;
    bool bIsForest = false;                             // also a node of Nature. Gaia's Blessing doubles its production.
    int Mineral = 0;                                    // TS_IRON and so on, 0 none
    bool bHasWildGame = false;
    bool bHasNightshade = false;
    bool bIsCorrupted = false;                          // gives nothing at all
    ETownTerrain Terrain = ETownTerrain::None;          // for buildings that need it
};

// The land, as towns need it. It belongs to World, which comes after this module, so it is passed in.
class ITownMap
{
public:
    virtual ~ITownMap() = default;

    virtual FTownSquare GetSquare(FMapPosition Position) const = 0;
    // Percent more gold for a town at this place, because of the sea and a river
    virtual int GetTradePercent(FMapPosition Position) const = 0;
    // The towns that a road connects with the town at this place
    virtual std::vector<FMapPosition> GetConnectedTowns(FMapPosition Position) const = 0;
};

#endif // TOWNS_I_TOWN_MAP_H
