#ifndef UNITS_UNIT_SUBSYSTEM_H
#define UNITS_UNIT_SUBSYSTEM_H

#include <cstddef>

#include "IUnits.h"

// UnitSubsystem.cpp: the data and what happens to a single unit. UnitValues.cpp: values that follow from the data.
// UnitHeroes.cpp: heroes and mercenaries. UnitTurn.cpp: the parts of a turn.
class FUnitSubsystem final : public IUnits
{
public:
    FUnitSubsystem(const FUnitTypeTable & InUnitTypes, const IWizards & InWizards, IItems & InItems, IRandom & InRandom,
        FIdGenerator & InIds, FGameEvents & InEvents, std::vector<FUnit> InUnits);

    std::optional<FUnitId> Create(const FNewUnit & NewUnit, const FOverlandEnchantmentSet & Enchantments) override;
    FUnit Make(const FNewUnit & NewUnit, const FOverlandEnchantmentSet & Enchantments) override;
    void Remove(FUnitId Unit, EUnitLoss Loss) override;

    const FUnit * Find(FUnitId Unit) const override;
    std::vector<FUnitId> GetAll() const override;
    int GetCount() const override { return static_cast<int>(Units.size()); }
    std::vector<FUnitId> GetAt(FMapPosition Position) const override;
    int CountAt(FMapPosition Position, FWizardId Wizard) const override;

    void SetOwner(FUnitId Unit, FWizardId Owner) override;
    void SetPosition(FUnitId Unit, FMapPosition Position, bool bIsInTower) override;
    void SetOrder(FUnitId Unit, EUnitOrder Order, FMapSquare Destination) override;
    void SetMovesLeft(FUnitId Unit, int MovesLeft) override;
    void SetFinished(FUnitId Unit, bool bIsFinished) override;
    void SetRoad(FUnitId Unit, int TurnsLeft, FMapSquare Start) override;
    void SetDamage(FUnitId Unit, int Damage) override;
    void SetEnchantments(FUnitId Unit, uint32_t UnitEnchantments) override;
    void SetMutations(FUnitId Unit, uint8_t Mutations) override;
    void ApplyChaosChannels(FUnitId Unit) override;
    void ApplyChaosChannels(FUnit & Unit) override;
    void AddExperience(FUnitId Unit, int Experience) override;
    void UpdateLevel(FUnitId Unit, const FOverlandEnchantmentSet & Enchantments) override;
    void UpdateLevel(FUnit & Unit, const FOverlandEnchantmentSet & Enchantments) const override;
    void UpdateBaseLevel(FUnit & Unit) const override;
    void SetMoveFailed(FUnitId Unit, bool bMoveFailed) override;
    void SetDrawPriority(FUnitId Unit, int DrawPriority) override;

    FArmyTotals GetTotals(FWizardId Wizard) const override;
    int GetGoldUpkeep(FUnitId Unit) const override;
    int GetManaUpkeep(FUnitId Unit) const override;
    int GetMoves(FUnitId Unit, const FOverlandEnchantmentSet & Enchantments) const override;
    int GetMaxHits(FUnitId Unit, const FOverlandEnchantmentSet & Enchantments) const override;
    int GetGoldUpkeep(const FUnit & Unit) const override;
    int GetManaUpkeep(const FUnit & Unit) const override;
    int GetMoves(const FUnit & Unit, const FOverlandEnchantmentSet & Enchantments) const override;
    int GetMaxHits(const FUnit & Unit, const FOverlandEnchantmentSet & Enchantments) const override;
    int GetFame(FWizardId Wizard, const FOverlandEnchantmentSet & Enchantments) const override;
    FStackMoves GetStackMoves(const std::vector<FUnitId> & Stack) const override;
    std::vector<FUnitId> GetBoatRiders(const std::vector<FUnitId> & Stack) const override;
    FStackMoves GetStackMoves(const std::vector<FUnit> & Stack) const override;
    std::vector<size_t> FindBoatRiders(const std::vector<FUnit> & Stack) const override;
    std::optional<FUnitId> FindWeakestOfTooMany(FMapPosition Position) const override;
    size_t FindWeakest(const std::vector<FUnit> & Stack) const override;

    const FHeroRoster & GetHeroes(FWizardId Wizard) const override;
    void SetHeroes(FWizardId Wizard, FHeroRoster Heroes) override;
    std::optional<EUnitType> PickHero(FWizardId Wizard, EHeroClass Class, std::optional<int> Fame) override;
    bool HasFreeHeroSlot(FWizardId Wizard) const override;
    std::optional<int> FindFreeHeroSlot(FWizardId Wizard) const override;
    std::optional<FUnitId> Hire(FWizardId Wizard, EUnitType Hero, FMapPosition Position) override;
    std::optional<FUnitId> Resurrect(FWizardId Wizard, EUnitType Hero, FMapPosition Position, const FOverlandEnchantmentSet & Enchantments) override;
    void SetHeroName(FUnitId Hero, const std::string & Name) override;
    void SetHeroItem(FUnitId Hero, int Slot, FItemId Item) override;
    std::optional<EUnitType> PickPrisoner(FWizardId Wizard) override;
    std::optional<FUnitId> AddPrisoner(FWizardId Wizard, EUnitType Hero, FMapPosition Position) override;

    std::optional<FMercenaryOffer> RollMercenaries(const FMercenaryInput & Input) override;

    void RefreshMoves(const FOverlandEnchantmentSet & Enchantments) override;
    void Train(const FOverlandEnchantmentSet & Enchantments, FWizardId TimeStop, const std::function<bool(FUnitId)> & ResistsStasis) override;
    void Heal(const FOverlandEnchantmentSet & Enchantments, FWizardId TimeStop, const std::vector<FGarrisonedTown> & Towns) override;

    void SetUpkeepPercent(FWizardId Wizard, int Percent) override;

    void TakeOver(std::vector<FUnit> InUnits) override;
    void Overwrite(const FUnit & Unit) override;
    FUnitId Adopt(const FUnit & Unit) override;
    void Forget(FUnitId Unit) override;

    void Serialize(FArchive & Archive) override;

private:
    struct FHeroesOfWizard
    {
        FWizardId Wizard;
        FHeroRoster Roster;

        void Serialize(FArchive & Archive) { Archive << Wizard << Roster; }
    };

    struct FUpkeepPercent
    {
        FWizardId Wizard;
        int Percent = 100;

        void Serialize(FArchive & Archive) { Archive << Wizard << Percent; }
    };

    // An unknown ID is a bug of the caller: then it is about nobody.
    const FUnit & Get(FUnitId Unit) const;
    FUnit & Change(FUnitId Unit);
    size_t FindIndex(FUnitId Unit) const;           // Units.size() when it is not there
    // Without those of the other plane in the same tower. As indexes into Units.
    std::vector<size_t> FindOnSquareOfPlane(FMapPosition Position) const;
    std::vector<FUnit> GetStack(const std::vector<FUnitId> & Stack) const;

    const FUnitTypeInfo & GetInfo(const FUnit & Unit) const;
    bool HasRetort(FWizardId Wizard, ERetort Retort) const;     // false for no wizard
    uint32_t GetHeroAbilities(const FUnit & Unit) const;        // HSA_, 0 when it is no hero
    std::vector<const FItem *> GetItemsOf(const FUnit & Unit) const;
    uint32_t GetItemPowers(const FUnit & Unit) const;           // IP_
    int GetUpkeepPercent(FWizardId Wizard) const;

    void AddTownBonuses(FUnit & Unit, const FOverlandEnchantmentSet & Enchantments);
    FHeroRoster & ChangeHeroes(FWizardId Wizard);
    void ReleaseHero(FUnit & Unit, EUnitLoss Loss);

    std::optional<FUnitId> AddHero(FWizardId Wizard, const FHero & Hero, FMapPosition Position);
    bool IsMercenary(EUnitType Type, const std::array<bool, NUM_PLANES> & bHasPlace) const;

    bool CanHeal(const FUnit & Unit) const;
    void TrainOne(FUnit & Unit, const FOverlandEnchantmentSet & Enchantments);
    void TrainWithArmsmasters(FWizardId Wizard, const FOverlandEnchantmentSet & Enchantments);
    int GetArmsmasterExperience(const std::vector<size_t> & Stack) const;
    std::vector<int> GetHealRates(const std::vector<FGarrisonedTown> & Towns) const;

    bool IsValid() const;

    const FUnitTypeTable & UnitTypes;
    const IWizards & Wizards;
    IItems & Items;
    IRandom & Random;
    FIdGenerator & Ids;
    FGameEvents & Events;

    std::vector<FUnit> Units;                       // in the order they were created
    std::vector<FHeroesOfWizard> AllHeroes;
    std::vector<FUpkeepPercent> UpkeepPercents;     // 100 for those who are not in it
    FUnit Nobody;
};

#endif // UNITS_UNIT_SUBSYSTEM_H
