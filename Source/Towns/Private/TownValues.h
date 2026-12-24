// Calculates what follows from a town and its surroundings. Nothing here changes a town.

#ifndef TOWNS_TOWN_VALUES_H
#define TOWNS_TOWN_VALUES_H

#include "ITowns.h"
#include "TownLand.h"

struct FTownFacts;

// The original corrects the number of farmers while it calculates, so the new number is part of the result.
struct FTownWork
{
    FTownOutput Output;
    int Farmers = 0;
};

struct FTownGrowth
{
    int Growth = 0;
    int Farmers = 0;
};

FTownWork CalculateWork(const FTown & Town, const FTownFacts & Facts);
FTownGrowth CalculateGrowth(const FTown & Town, const FTownFacts & Facts);

int CountRebels(const FTown & Town, const FTownFacts & Facts);
int CountMinimumFarmers(const FTown & Town, const FTownFacts & Facts);
int CalculateMaximumPopulation(const FTown & Town, const FTownFacts & Facts);
int CalculateFoodOfLand(const FTown & Town, const FTownLand & Land);

FMiners GetMiners(const FTown & Town);

#endif // TOWNS_TOWN_VALUES_H
