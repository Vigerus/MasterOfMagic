#ifndef TOWNS_TOWN_SUBSYSTEM_H
#define TOWNS_TOWN_SUBSYSTEM_H

#include "ITowns.h"

// Skeleton: keeps, saves and loads towns. Everything that needs a rule does nothing yet.
class FTownSubsystem final : public ITowns
{
public:
    explicit FTownSubsystem(FIdGenerator & InIds) : Ids(InIds) {}

    const FTown * Find(FCityId Town) const override;
    std::vector<FCityId> GetAll() const override;
    std::optional<FCityId> FindAt(FMapPosition Position) const override;
    std::optional<FCapital> GetCapital(FWizardId Wizard) const override;
    void SetCapital(const FCapital & Capital) override;

    FTownOutput CalculateOutput(FCityId, const FTownInput &) const override { return {}; }
    int GetRebels(FCityId, const FTownInput &) const override { return 0; }
    int GetMaximumPopulation(FCityId, const FTownInput &) const override { return 0; }
    int GetMinimumFarmers(FCityId, const FTownInput &) const override { return 0; }
    int GetPopulationGrowth(FCityId, const FTownInput &) const override { return 0; }
    FTownTotals GetTotals(FWizardId) const override { return {}; }
    int GetEnchantmentUpkeep(FWizardId) const override { return 0; }

    bool CanProduce(FCityId, const FProduct &, const std::vector<FProduct> &, const FTownInput &) const override { return false; }
    int GetCost(FCityId, const FProduct &, const FTownInput &) const override { return 0; }
    int GetCostToBuy(FCityId, const FTownInput &) const override { return 0; }
    FSellAnswer CanSell(FCityId, EBuilding) const override { return {ESellResult::NotThere, EBuilding::None, 0}; }

    EActionResult SetFarmers(FCityId, int, const FTownInput &) override { return EActionResult::NotPossible; }
    EActionResult SetQueue(FCityId, const std::vector<FProduct> &, const FTownInput &) override { return EActionResult::NotPossible; }
    EActionResult Buy(FCityId, const FTownInput &) override { return EActionResult::NotPossible; }
    EActionResult Sell(FCityId, EBuilding, const FTownInput &) override { return EActionResult::NotPossible; }
    void SetName(FCityId Town, const std::string & Name) override;

    std::optional<FCityId> Found(FMapPosition, ERace, FWizardId, const FTownInput &) override { return std::nullopt; }
    void Destroy(FCityId) override {}
    void SetOwner(FCityId, FWizardId, const FTownInput &) override {}
    std::vector<EBuilding> Damage(FCityId, int, int, const FTownInput &) override { return {}; }
    bool RemoveBuilding(FCityId, EBuilding) override { return false; }
    void SetEnchantment(FCityId Town, ECityEnchantment Enchantment, FWizardId Wizard) override;
    void SetNightshadeCount(FCityId Town, int Count) override;
    void SetPopulation(FCityId, int, int) override {}
    void AddKnownBy(FCityId, FWizardId) override {}

    void GrowOutposts(const FTownInput &) override {}
    void Grow(const FTownInput &, const std::function<void(FCityId)> &) override {}
    void Update(FCityId, const FTownInput &) override {}
    void ForgetRemovedBuildings() override {}

    std::vector<FCityId> GetUndecided(FWizardId) const override { return {}; }
    void SetChoosesProducts(FWizardId, bool) override {}
    void SetBonus(FWizardId, const FTownBonus &) override {}

    void TakeOver(std::vector<FTown> InTowns, std::vector<FCapital> InCapitals) override;
    void Overwrite(const FTown & Town) override;

    void Serialize(FArchive & Archive) override;

private:
    FTown & Change(FCityId Town);

    FIdGenerator & Ids;

    std::vector<FTown> Towns;               // in the order they were founded
    std::vector<FCapital> Capitals;
    FTown Nowhere;
};

#endif // TOWNS_TOWN_SUBSYSTEM_H
