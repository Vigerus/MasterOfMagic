// Modules that do nothing, as a base for fakes: a fake only overrides what its test needs, and does not break when an interface grows.

#ifndef TESTS_EMPTY_MODULES_H
#define TESTS_EMPTY_MODULES_H

#include "IHeroes.h"
#include "IItems.h"
#include "IUnits.h"

class FEmptyItems : public IItems
{
public:
    std::vector<size_t> GetUsedPrefabs() const override { return {}; }
    int GetCount() const override { return 0; }
    FItemId CreateRandom(int, FWizardId, int) override { return {}; }
    FItemId CreateRandomForBooks(int, const std::array<int, NUM_MAGIC_TYPES> &, int) override { return {}; }
    void TakeOver(std::vector<FItem>, const std::vector<size_t> &) override {}
    FItemId Add(const FItem &) override { return {}; }
    void Remove(FItemId) override {}
    const FItem * Find(FItemId) const override { return nullptr; }
    FItem Calculate(const FItemDesign &) const override { return {}; }
    FVault GetVault(FWizardId) const override { return {}; }
    void SetVaultItem(FWizardId, int, FItemId) override {}
    void Serialize(FArchive &) override {}
};


class FEmptyHeroes : public IHeroes
{
public:
    void Clear() override {}
    void Roll() override {}
    const FHero & Get(FWizardId, EUnitType) const override { return Empty; }
    void Set(FWizardId, EUnitType, const FHero &) override {}
    std::vector<EUnitType> GetDead(FWizardId) const override { return {}; }
    std::optional<EUnitType> PickRandom(FWizardId, EClass, bool, int) override { return std::nullopt; }
    void Serialize(FArchive &) override {}

private:
    FHero Empty;
};


class FEmptyUnits : public IUnits
{
public:
    FUnitId Adopt(const FUnit &) override { return FUnitId(); }
    void Forget(FUnitId) override {}
    std::optional<FUnitId> Create(const FNewUnit &, const FOverlandEnchantmentSet &) override { return std::nullopt; }
    FUnit Make(const FNewUnit &, const FOverlandEnchantmentSet &) override { return {}; }
    void Remove(FUnitId, EUnitLoss) override {}

    const FUnit * Find(FUnitId) const override { return nullptr; }
    std::vector<FUnitId> GetAll() const override { return {}; }
    int GetCount() const override { return 0; }
    std::vector<FUnitId> GetAt(FMapPosition) const override { return {}; }
    int CountAt(FMapPosition, FWizardId) const override { return 0; }

    void SetPosition(FUnitId, FMapPosition, bool) override {}
    void SetOrder(FUnitId, EUnitOrder, FMapSquare) override {}
    void SetMovesLeft(FUnitId, int) override {}
    void SetFinished(FUnitId, bool) override {}
    void SetRoad(FUnitId, int, FMapSquare) override {}
    void SetDamage(FUnitId, int) override {}
    void SetEnchantments(FUnitId, uint32_t) override {}
    void SetMutations(FUnitId, uint8_t) override {}
    void ApplyChaosChannels(FUnitId) override {}
    void ApplyChaosChannels(FUnit &) override {}
    void AddExperience(FUnitId, int) override {}
    void UpdateLevel(FUnitId, const FOverlandEnchantmentSet &) override {}
    void UpdateLevel(FUnit &, const FOverlandEnchantmentSet &) const override {}
    void UpdateBaseLevel(FUnit &) const override {}
    void SetOwner(FUnitId, FWizardId) override {}
    void SetMoveFailed(FUnitId, bool) override {}
    void SetDrawPriority(FUnitId, int) override {}
    void TakeOver(std::vector<FUnit>) override {}
    void Overwrite(const FUnit &) override {}

    FArmyTotals GetTotals(FWizardId) const override { return {}; }
    int GetGoldUpkeep(FUnitId) const override { return 0; }
    int GetManaUpkeep(FUnitId) const override { return 0; }
    int GetMoves(FUnitId, const FOverlandEnchantmentSet &) const override { return 0; }
    int GetMaxHits(FUnitId, const FOverlandEnchantmentSet &) const override { return 0; }
    int GetGoldUpkeep(const FUnit &) const override { return 0; }
    int GetManaUpkeep(const FUnit &) const override { return 0; }
    int GetMoves(const FUnit &, const FOverlandEnchantmentSet &) const override { return 0; }
    int GetMaxHits(const FUnit &, const FOverlandEnchantmentSet &) const override { return 0; }
    int GetFame(FWizardId, const FOverlandEnchantmentSet &) const override { return 0; }
    FStackMoves GetStackMoves(const std::vector<FUnitId> &) const override { return {}; }
    std::vector<FUnitId> GetBoatRiders(const std::vector<FUnitId> &) const override { return {}; }
    FStackMoves GetStackMoves(const std::vector<FUnit> &) const override { return {}; }
    std::vector<size_t> FindBoatRiders(const std::vector<FUnit> &) const override { return {}; }
    std::optional<FUnitId> FindWeakestOfTooMany(FMapPosition) const override { return std::nullopt; }
    size_t FindWeakest(const std::vector<FUnit> &) const override { return 0; }

    bool HasFreeHeroSlot(FWizardId) const override { return false; }
    std::optional<int> FindFreeHeroSlot(FWizardId) const override { return std::nullopt; }
    std::optional<FUnitId> Hire(FWizardId, EUnitType, FMapPosition) override { return std::nullopt; }
    std::optional<FUnitId> Resurrect(FWizardId, EUnitType, FMapPosition, const FOverlandEnchantmentSet &) override { return std::nullopt; }
    void SetHeroName(FUnitId, const std::string &) override {}
    void SetHeroItem(FUnitId, int, FItemId) override {}
    std::optional<EUnitType> PickPrisoner(FWizardId) override { return std::nullopt; }
    void AddPrisoner(FWizardId, EUnitType, FMapPosition) override {}

    std::optional<FMercenaryOffer> RollMercenaries(const FMercenaryInput &) override { return std::nullopt; }

    void RefreshMoves(const FOverlandEnchantmentSet &) override {}
    void Train(const FOverlandEnchantmentSet &, FWizardId, const std::function<bool(FUnitId)> &) override {}
    void Heal(const FOverlandEnchantmentSet &, FWizardId, const std::vector<FGarrisonedTown> &) override {}

    void SetUpkeepPercent(FWizardId, int) override {}

    void Serialize(FArchive &) override {}
};

#endif // TESTS_EMPTY_MODULES_H
