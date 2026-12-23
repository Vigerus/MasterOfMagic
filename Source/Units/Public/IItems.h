// Provisional: only what World needs so far.

#ifndef UNITS_I_ITEMS_H
#define UNITS_I_ITEMS_H

#include <memory>

#include "GameIds.h"

class IRandom;
class IWizards;

class IItems
{
public:
    virtual ~IItems() = default;

    // A random item for the books of the wizard, as Make_Item(). It belongs to nobody yet.
    virtual FItemId CreateRandom(int Power, FWizardId Wizard, int CostLimit) = 0;

    virtual void Serialize(FArchive & Archive) = 0;
};

std::unique_ptr<IItems> CreateItems(IWizards & Wizards, IRandom & Random, FIdGenerator & Ids);

#endif // UNITS_I_ITEMS_H
