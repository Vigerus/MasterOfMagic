#ifndef UNITS_UNIT_SUBSYSTEM_H
#define UNITS_UNIT_SUBSYSTEM_H

#include "IUnits.h"

// Skeleton: it keeps, saves and loads, nothing else yet.
class FUnitSubsystem final : public IUnits
{
public:
    explicit FUnitSubsystem(std::vector<FUnit> InUnits);

    std::optional<FUnitId> Create(const FNewUnit &, const FOverlandEnchantmentSet &) override { return std::nullopt; }
    void Remove(FUnitId, EUnitLoss) override {}

    const FUnit * Find(FUnitId Unit) const override;
    std::vector<FUnitId> GetAll() const override;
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
    void AddExperience(FUnitId, int, const FOverlandEnchantmentSet &) override {}

    FArmyTotals GetTotals(FWizardId) const override { return {}; }
    int GetGoldUpkeep(FUnitId) const override { return 0; }
    int GetManaUpkeep(FUnitId) const override { return 0; }
    int GetMoves(FUnitId, const FOverlandEnchantmentSet &) const override { return 0; }
    int GetMaxHits(FUnitId, const FOverlandEnchantmentSet &) const override { return 0; }
    int GetFame(FWizardId, const FOverlandEnchantmentSet &) const override { return 0; }
    FStackMoves GetStackMoves(const std::vector<FUnitId> &) const override { return {}; }
    std::vector<FUnitId> GetBoatRiders(const std::vector<FUnitId> &) const override { return {}; }
    std::optional<FUnitId> FindWeakestOfTooMany(FMapPosition) const override { return std::nullopt; }

    bool HasFreeHeroSlot(FWizardId) const override { return false; }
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

    void Serialize(FArchive & Archive) override;

private:
    std::vector<FUnit> Units;       // in the order they were created
};

#endif // UNITS_UNIT_SUBSYSTEM_H
