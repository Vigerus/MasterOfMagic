#ifndef TOWNS_TOWN_LAND_H
#define TOWNS_TOWN_LAND_H

#include <vector>

#include "ITownMap.h"

struct FTown;

// FTownSquare::Mineral, the TS_ values of the original
enum class EMineral
{
    None,
    Iron,
    Coal,
    Silver,
    Gold,
    Gems,
    Mithril,
    Adamantium,
    Quork,
    Crysx
};

// Who digs for minerals
struct FMiners
{
    bool bAreDwarves = false;
    bool bHaveGuild = false;
};

struct FWorkedSquare
{
    FMapSquare Place;
    FTownSquare Land;
    bool bIsShared = false;
};

// The squares a town works on: 5 x 5 without the corners, and without corrupted ones. Two or more towns can share a square,
// then each gets half of it, rounded down per square after all bonuses.
class FTownLand
{
public:
    FTownLand(FMapPosition Center, const std::vector<FTown> & AllTowns, const ITownMap & Map);

    int GetFoodQuarters() const;
    int GetWildGameFood() const;
    int GetProductionPercent(bool bHasGaiasBlessing) const;
    int GetGold(const FMiners & Miners) const;
    int GetPower(const FMiners & Miners) const;
    int GetGoldFrom(EMineral Mineral, const FMiners & Miners) const;        // of one kind only
    int GetPowerFrom(EMineral Mineral, const FMiners & Miners) const;
    int GetUnitCostReduction(const FMiners & Miners) const;     // percent
    bool HasMineral(EMineral Mineral) const;                    // for weapons
    bool HasTerrain(ETownTerrain Terrain) const;

    // Row by row
    const std::vector<FWorkedSquare> & GetSquares() const { return Squares; }

private:
    // The sum of what each square gives, half of it for a shared one
    template<typename TGetYield>
    int Sum(TGetYield GetYield) const;

    std::vector<FWorkedSquare> Squares;
};

bool HasWaterNearby(FMapPosition Center, const ITownMap & Map);

#endif // TOWNS_TOWN_LAND_H
