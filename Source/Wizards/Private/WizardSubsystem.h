#ifndef WIZARDS_WIZARD_SUBSYSTEM_H
#define WIZARDS_WIZARD_SUBSYSTEM_H

#include "IWizards.h"

// Skeleton: keeps, saves and loads the wizards. What calculates or changes something does nothing yet.
class FWizardSubsystem final : public IWizards
{
public:
    explicit FWizardSubsystem(FIdGenerator & InIds) : Ids(InIds) {}

    FWizardId Add(const FWizard & Wizard) override;
    std::vector<FWizardId> GetAll() const override;
    const FWizard & Get(FWizardId Wizard) const override;

    void AddGold(FWizardId, int) override {}
    void AddMana(FWizardId, int) override {}
    void AddFame(FWizardId, int) override {}
    void AddSkillPoints(FWizardId, int) override {}
    void AddVolcanoes(FWizardId, int) override {}
    void AddBook(FWizardId, int) override {}
    void AddRetort(FWizardId, ERetort) override {}
    void SetSpellState(FWizardId, ESpell, ESpellState) override {}
    void SetSkillLeft(FWizardId, int) override {}

    EActionResult SetPowerShares(FWizardId, const FPowerShares &) override { return EActionResult::NotPossible; }
    EActionResult SetTaxRate(FWizardId, int) override { return EActionResult::NotPossible; }
    EActionResult ExchangeGoldForMana(FWizardId, int) override { return EActionResult::NotPossible; }
    EActionResult ExchangeManaForGold(FWizardId, int) override { return EActionResult::NotPossible; }

    int GetCastingSkill(FWizardId) const override { return 0; }
    int GetResearchBonus(FWizardId, ESpell) const override { return 0; }
    int GetCastingCostReduction(FWizardId, ESpell) const override { return 0; }
    int GetGoldIncome(const FGoldIncomeInput &) const override { return 0; }
    FMagicIncome GetMagicIncome(FWizardId, const FMagicIncomeInput &) const override { return {}; }

    void UpdatePower(const FPowerInput &) override {}
    void UpdateNominalSkill(FWizardId) override {}
    void ApplyGoldIncome(FWizardId, int) override {}
    void ApplyMagicIncome(FWizardId, const FMagicIncome &) override {}
    void PayUpkeep(FWizardId, int, int) override {}
    void LimitReserves() override {}

    void Serialize(FArchive & Archive) override;

private:
    FIdGenerator & Ids;

    std::vector<FWizard> Wizards;
};

#endif // WIZARDS_WIZARD_SUBSYSTEM_H
