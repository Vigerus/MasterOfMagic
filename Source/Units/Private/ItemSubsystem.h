#ifndef UNITS_ITEM_SUBSYSTEM_H
#define UNITS_ITEM_SUBSYSTEM_H

#include "IItems.h"

// Skeleton, does nothing yet.
class FItemSubsystem final : public IItems
{
public:
    FItemId CreateRandom(int, FWizardId, int) override { return {}; }
    FItemId Add(const FItem &) override { return {}; }
    void Remove(FItemId) override {}
    const FItem * Find(FItemId) const override { return nullptr; }
    FItem Calculate(const FItemDesign &) const override { return {}; }
    FVault GetVault(FWizardId) const override { return {}; }
    void SetVaultItem(FWizardId, int, FItemId) override {}
    void Serialize(FArchive & Archive) override { Archive.Block("Items", 1, [] {}); }
};

#endif // UNITS_ITEM_SUBSYSTEM_H
