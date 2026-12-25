#ifndef TOWNS_TOWN_SUBSYSTEM_H
#define TOWNS_TOWN_SUBSYSTEM_H

#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "ITowns.h"
#include "TownFacts.h"
#include "TownQueueRules.h"

class FTownSubsystem final : public ITowns
{
public:
    FTownSubsystem(const FTownTables & InTables, const FUnitTypeTable & InUnitTypes, const FGameSettings & InSettings, IWizards & InWizards, IUnits & InUnits,
        IRandom & InRandom, FIdGenerator & InIds, FGameEvents & InEvents);

    const FTown * Find(FCityId Town) const override;
    std::vector<FCityId> GetAll() const override;
    std::optional<FCityId> FindAt(FMapPosition Position) const override;
    std::optional<FCapital> GetCapital(FWizardId Wizard) const override;
    void SetCapital(const FCapital & Capital) override;

    FTownOutput CalculateOutput(FCityId Town, const FTownInput & Input) const override;
    int GetRebels(FCityId Town, const FTownInput & Input) const override;
    int GetMaximumPopulation(FCityId Town, const FTownInput & Input) const override;
    int GetMinimumFarmers(FCityId Town, const FTownInput & Input) const override;
    FTownGrowth GetPopulationGrowth(FCityId Town, const FTownInput & Input) const override;
    FTownDetails GetDetails(FCityId Town, ETownResource Resource, const FTownInput & Input) const override;
    FTownTotals GetTotals(FWizardId Wizard) const override;
    int GetEnchantmentUpkeep(FWizardId Wizard) const override;
    int GetEnchantmentUpkeep(FCityId Town, FWizardId Wizard) const override;

    bool CanProduce(FCityId Town, const FProduct & Product, const std::vector<FProduct> & Queue, const FTownInput & Input) const override;
    bool HasLandFor(FCityId Town, EBuilding Building, const ITownMap & Map) const override;
    int GetCost(FCityId Town, const FProduct & Product, const FTownInput & Input) const override;
    int GetCostToBuy(FCityId Town, const FTownInput & Input) const override;
    FSellAnswer CanSell(FCityId Town, EBuilding Building) const override;

    EActionResult SetFarmers(FCityId Town, int Farmers, const FTownInput & Input) override;
    EActionResult SetQueue(FCityId Town, const std::vector<FProduct> & Queue, const FTownInput & Input) override;
    void SynchronizeQueue(FCityId Town) override;
    void DropImpossibleProducts(FCityId Town, const FTownInput & Input) override;
    EActionResult Buy(FCityId Town, const FTownInput & Input) override;
    EActionResult Sell(FCityId Town, EBuilding Building, const FTownInput & Input) override;
    void SetName(FCityId Town, const std::string & Name) override;

    std::optional<FCityId> Found(FMapPosition Position, ERace Race, FWizardId Owner, const FTownInput & Input) override;
    void Destroy(FCityId Town) override;
    void SetOwner(FCityId Town, FWizardId Owner, const FTownInput & Input) override;
    std::vector<EBuilding> Damage(FCityId Town, int PopulationLost, int Percent, const FTownInput & Input) override;
    bool RemoveBuilding(FCityId Town, EBuilding Building) override;
    void SetEnchantment(FCityId Town, ECityEnchantment Enchantment, FWizardId Wizard) override;
    void SetNightshadeCount(FCityId Town, int Count) override;
    void SetPopulation(FCityId Town, int Population, int Growth) override;
    void AddKnownBy(FCityId Town, FWizardId Wizard) override;

    void GrowOutposts(const FTownInput & Input) override;
    void Grow(const FTownInput & Input, const FTownTurnCalls & Calls) override;
    void Update(FCityId Town, const FTownInput & Input) override;
    void ForgetRemovedBuildings() override;
    void AllowSelling(FWizardId Wizard) override;

    std::vector<FCityId> GetUndecided(FWizardId Wizard) const override;
    void SetLeader(FWizardId Wizard, ETownLeader Leader) override;
    ETownLeader GetLeader(FWizardId Wizard) const override;
    void SetBonus(FWizardId Wizard, const FTownBonus & Bonus) override;

    void TakeOver(std::vector<FTown> InTowns, std::vector<FCapital> InCapitals) override;
    void Overwrite(const FTown & Town) override;
    FCityId Adopt(const FTown & Town) override;
    void Forget(FCityId Town) override;

    void Serialize(FArchive & Archive) override;

private:
    struct FWizardBonus
    {
        FWizardId Wizard;
        FTownBonus Bonus;

        void Serialize(FArchive & Archive) { Archive << Wizard << Bonus; }
    };

    struct FWizardLeader
    {
        FWizardId Wizard;
        ETownLeader Leader = ETownLeader::Person;

        void Serialize(FArchive & Archive) { Archive << Wizard << Leader; }
    };

    // An unknown ID is a bug of the caller: then it is an empty town, and a change goes nowhere.
    const FTown & Get(FCityId Town) const;
    FTown & Change(FCityId Town);
    bool IsValid(const FTown & Town) const;
    bool IsValid() const;

    // What the calculations need, collected from here and the other modules
    FTownFacts GetFacts(const FTown & Town, const FTownInput & Input) const;
    void AddFactsAboutOwner(FTownFacts & Facts, const FTown & Town) const;
    int GetRoadTradePercent(const FTown & Town, const ITownMap & Map) const;
    int CountGarrison(const FTown & Town) const;
    FTownBonus GetBonus(FWizardId Wizard) const;

    std::vector<EBuilding> DestroyBuildings(FTown & Town, int Percent) const;
    void UpdateOutput(FTown & Town, const FTownInput & Input) const;
    void Report(FTownReport::EKind Kind, const FTown & Town, const FProduct & Product = {}) const;

    // Products
    bool HasRequirements(const FTown & Town, const FProduct & Product, const std::vector<FProduct> & Queue) const;      // without the land
    bool HasLandFor(const FTown & Town, const FProduct & Product, const ITownMap & Map) const;
    FCanProduce MakeTest(const FTown & Town, const ITownMap & Map) const;       // the arguments must live as long as the result
    int CalculateCost(const FTown & Town, const FProduct & Product, const FTownInput & Input) const;
    int CalculateCostLeft(const FTown & Town, const FTownInput & Input) const;

    bool IsLedByComputer(const FTown & Town) const;
    void SynchronizeQueue(FTown & Town) const;
    void StartNextProduct(FTown & Town, const FTownInput & Input) const;
    void SkipProduct(FTown & Town) const;
    void TakeFromQueue(FTown & Town) const;
    void BecomeUndecided(FTown & Town) const;
    void DropFromQueue(FTown & Town, const FTownInput & Input) const;
    void DropImpossibleProducts(FTown & Town, const FTownInput & Input) const;
    void DropProductWithoutBuildings(FTown & Town) const;

    // The parts of GrowOutposts(). The list goes from one outpost to the next.
    using FSquareList = std::array<FMapSquare, CITY_AREA_SIZE>;
    int SumMineralGrowth(size_t Index, const FTownLand & Land, FSquareList & Squares, const ITownMap & Map) const;
    void GrowOutpost(FTown & Town, int GrowthFromLand) const;

    // The parts of Grow(). Index in Towns: the town there can be another one afterwards.
    void DevelopOutpost(size_t Index, const FTownInput & Input, const FTownTurnCalls & Calls);
    void BecomeTown(FTown & Town, const FTownInput & Input) const;
    void ChangePopulation(FTown & Town, const FTownInput & Input);
    void AddCitizen(FTown & Town, const FTownFacts & Facts) const;
    void LoseCitizen(FTown & Town) const;
    void Produce(size_t Index, const FTownInput & Input, const FTownTurnCalls & Calls);
    void WorkOnProduct(size_t Index, const FTownInput & Input, const FTownTurnCalls & Calls);
    void FinishBuilding(FTown & Town, const FTownInput & Input) const;
    void FinishUnit(size_t Index, const FTownInput & Input, const FTownTurnCalls & Calls);
    bool CreateUnit(const FTown & Town, const FTownInput & Input) const;
    bool HaveSettlersToStay(const FTown & Town) const;
    bool IsSettlers(EUnitType Type) const;
    void SendSettlers(size_t Index, const FTownTurnCalls & Calls);
    void Disappear(size_t Index, const FTownTurnCalls & Calls);

    const FTownTables & Tables;
    const FUnitTypeTable & UnitTypes;
    const FGameSettings & Settings;
    IWizards & Wizards;
    IUnits & Units;
    IRandom & Random;
    FIdGenerator & Ids;
    FGameEvents & Events;

    std::vector<FTown> Towns;               // in the order they were founded
    std::vector<FCapital> Capitals;
    std::vector<FWizardBonus> Bonuses;
    std::vector<FWizardLeader> Leaders;
    FTown Nowhere;
};

#endif // TOWNS_TOWN_SUBSYSTEM_H
