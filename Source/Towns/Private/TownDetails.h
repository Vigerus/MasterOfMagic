#ifndef TOWNS_TOWN_DETAILS_H
#define TOWNS_TOWN_DETAILS_H

#include "ITowns.h"

struct FTownFacts;

FTownDetails CalculateDetails(const FTown & Town, ETownResource Resource, const FTownFacts & Facts);

#endif // TOWNS_TOWN_DETAILS_H
