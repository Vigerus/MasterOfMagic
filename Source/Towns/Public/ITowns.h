// Provisional: only what Wizards needs so far.

#ifndef TOWNS_I_TOWNS_H
#define TOWNS_I_TOWNS_H

#include <memory>

#include "GameIds.h"

class IWizards;

// What all towns of a wizard give per turn
struct FTownTotals
{
    int Gold = 0;               // after the upkeep of buildings
    int SpareFood = 0;
    int SpareFoodHalves = 0;    // half the spare food of each town, rounded down per town, is sold
    int Power = 0;
    int Research = 0;
};

class ITowns
{
public:
    virtual ~ITowns() = default;

    virtual FTownTotals GetTotals(FWizardId Wizard) const = 0;

    virtual void Serialize(FArchive & Archive) = 0;
};

std::unique_ptr<ITowns> CreateTowns(IWizards & Wizards, FIdGenerator & Ids);

#endif // TOWNS_I_TOWNS_H
