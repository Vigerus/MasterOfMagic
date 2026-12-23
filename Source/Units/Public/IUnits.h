// Provisional: only what World and Wizards need so far.

#ifndef UNITS_I_UNITS_H
#define UNITS_I_UNITS_H

#include <memory>
#include <optional>

#include "GameIds.h"
#include "MapPosition.h"
#include "UnitTypes.h"

class IRandom;
class IWizards;

// What all units of a wizard cost and give per turn
struct FArmyTotals
{
    int GoldUpkeep = 0;
    int ManaUpkeep = 0;
    int NormalUnits = 0;        // that eat
    int NobleHeroes = 0;
    int SageResearch = 0;
    int HeroFame = 0;
};

class IUnits
{
public:
    virtual ~IUnits() = default;

    virtual FArmyTotals GetTotals(FWizardId Wizard) const = 0;

    // Units of the wizard on the square
    virtual int CountAt(FMapPosition Position, FWizardId Wizard) const = 0;

    // Heroes. A prisoner costs nothing.
    virtual bool HasFreeHeroSlot(FWizardId Wizard) const = 0;
    virtual std::optional<EUnitType> PickPrisoner(FWizardId Wizard) = 0;
    virtual void AddPrisoner(FWizardId Wizard, EUnitType Hero, FMapPosition Position) = 0;

    virtual void Serialize(FArchive & Archive) = 0;
};

std::unique_ptr<IUnits> CreateUnits(IWizards & Wizards, IRandom & Random, FIdGenerator & Ids);

#endif // UNITS_I_UNITS_H
