#ifndef UNITS_ITEM_SUBSYSTEM_H
#define UNITS_ITEM_SUBSYSTEM_H

#include <array>
#include <cstddef>
#include <functional>
#include <optional>
#include <vector>

#include "IItems.h"

class FItemSubsystem final : public IItems
{
public:
    FItemSubsystem(const FItemTables & InTables, const FSpellTable & InSpells, const IWizards & InWizards, IRandom & InRandom, FIdGenerator & InIds,
        std::function<bool()> InRollFourPowers);

    FItemId CreateRandom(int Power, FWizardId Wizard, int CostLimit) override;
    FItemId CreateRandomForBooks(int Power, const std::array<int, NUM_MAGIC_TYPES> & Books, int CostLimit) override;
    FItemId Add(const FItem & Item) override;
    void Remove(FItemId Item) override;
    const FItem * Find(FItemId Item) const override;
    FItem Calculate(const FItemDesign & Design) const override;

    FVault GetVault(FWizardId Wizard) const override;
    void SetVaultItem(FWizardId Wizard, int Slot, FItemId Item) override;

    std::vector<size_t> GetUsedPrefabs() const override;
    int GetCount() const override { return static_cast<int>(Items.size()); }
    void TakeOver(std::vector<FItem> InItems, const std::vector<size_t> & InUsedPrefabs) override;

    void Serialize(FArchive & Archive) override;

private:
    struct FWizardVault
    {
        FWizardId Wizard;
        FVault Items;

        void Serialize(FArchive & Archive);
    };

    std::optional<size_t> PickPrefab(int Power, const std::array<int, NUM_MAGIC_TYPES> & Books, int CostLimit);
    bool IsSuitable(size_t Prefab, int Power, const std::array<int, NUM_MAGIC_TYPES> & Books, int CostLimit) const;
    bool HasValidItems() const;
    bool HasValidVaults() const;

    const FItemTables & Tables;
    const FSpellTable & Spells;
    const IWizards & Wizards;
    IRandom & Random;
    FIdGenerator & Ids;
    std::function<bool()> RollFourPowers;

    std::vector<FItem> Items;                               // in the order they were added
    std::vector<FWizardVault> Vaults;                       // only of wizards who put something in
    std::array<bool, NUM_PREFAB_ITEMS> UsedPrefabs = {};    // index: FItemTables::Prefabs
};

#endif // UNITS_ITEM_SUBSYSTEM_H
