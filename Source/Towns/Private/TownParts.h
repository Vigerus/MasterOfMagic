#ifndef TOWNS_TOWN_PARTS_H
#define TOWNS_TOWN_PARTS_H

#include <algorithm>
#include <array>
#include <cstddef>

#include "ITowns.h"
#include "TownFacts.h"

// Small parts that what a town earns (TownValues) and the windows with the details (TownDetails) have in common

struct FBuildingYield
{
    EBuilding Building;
    int Amount;
};

inline constexpr std::array ReligiousPower =
{
    FBuildingYield{EBuilding::Shrine, 1}, FBuildingYield{EBuilding::Temple, 2}, FBuildingYield{EBuilding::Parthenon, 3},
    FBuildingYield{EBuilding::Cathedral, 4}
};


template<size_t TCount>
int SumOfBuildings(const FTown & Town, const std::array<FBuildingYield, TCount> & Yields)
{
    int Sum = 0;
    for(const FBuildingYield & Yield : Yields)
    {
        Sum += Town.Has(Yield.Building) ? Yield.Amount : 0;
    }
    return Sum;
}


inline int GetPercent(int Value, int Percent)
{
    return (Value * Percent) / 100;
}


inline int GetFoodPerFarmer(const FTown & Town)
{
    return ((Town.Race == ERace::Halfling) || Town.Has(EBuilding::AnimistsGuild)) ? 3 : 2;
}


inline int CalculateTradePercent(const FTown & Town, const FTownFacts & Facts)
{
    const int Percent = Facts.TradePercent + ((Town.Race == ERace::Nomad) ? 50 : 0);
    return std::min(Percent, Town.Population * 3);
}


inline int CalculateTaxes(const FTown & Town, const FTownFacts & Facts, int Rebels)
{
    const int Citizens = Town.Population - Rebels;
    const int Taxes = Town.Owner.IsValid() ? ((Citizens * Facts.TaxRate) / 2) : Citizens;
    return (Town.Race == ERace::Dwarf) ? (Taxes * 2) : Taxes;
}


inline int CalculatePowerOfPeople(const FTown & Town)
{
    switch(Town.Race)
    {
        case ERace::DarkElf:
            return Town.Population;
        case ERace::HighElf:
        case ERace::Beastman:
        case ERace::Draconian:
            return Town.Population / 2;
        default:
            return 0;
    }
}


inline int CalculatePowerOfCapital(const FTown & Town, const FTownFacts & Facts)
{
    constexpr int PowerOnMyrror = 5;
    return Facts.bIsCapital ? (Facts.BookCount + ((Town.Position.Plane == EPlane::Myrror) ? PowerOnMyrror : 0)) : 0;
}

#endif // TOWNS_TOWN_PARTS_H
