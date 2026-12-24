#ifndef WIZARDS_WIZARD_SUBSYSTEM_H
#define WIZARDS_WIZARD_SUBSYSTEM_H

#include "IWizards.h"

class FWizardSubsystem final : public IWizards
{
public:
    FWizardSubsystem(const FSpellTable & InSpells, FIdGenerator & InIds) : Spells(InSpells), Ids(InIds) {}

    FWizardId Add(const FWizard & Wizard) override;
    std::vector<FWizardId> GetAll() const override;
    const FWizard & Get(FWizardId Wizard) const override;

    void AddGold(FWizardId Wizard, int Amount) override;
    void AddMana(FWizardId Wizard, int Amount) override;
    void AddFame(FWizardId Wizard, int Amount) override;
    void AddSkillPoints(FWizardId Wizard, int Amount) override;
    void AddVolcanoes(FWizardId Wizard, int Amount) override;
    void AddBook(FWizardId Wizard, int Realm) override;
    void AddRetort(FWizardId Wizard, ERetort Retort) override;
    void SetSpellState(FWizardId Wizard, ESpell Spell, ESpellState State) override;
    void SetSkillLeft(FWizardId Wizard, int Skill) override;

    EActionResult SetPowerShares(FWizardId Wizard, const FPowerShares & Shares) override;
    EActionResult SetTaxRate(FWizardId Wizard, int Rate) override;
    EActionResult ExchangeGoldForMana(FWizardId Wizard, int Gold) override;
    EActionResult ExchangeManaForGold(FWizardId Wizard, int Mana) override;

    int GetCastingSkill(FWizardId Wizard) const override;
    int GetResearchBonus(FWizardId Wizard, ESpell Spell) const override;
    int GetCastingCostReduction(FWizardId Wizard, ESpell Spell) const override;
    int GetGoldIncome(const FGoldIncomeInput & Input) const override;
    int GetResearchPoints(FWizardId Wizard, const FMagicIncomeInput & Input) const override;
    FMagicIncome GetMagicIncome(FWizardId Wizard, const FMagicIncomeInput & Input) const override;

    void UpdatePower(const FPowerInput & Input) override;
    void UpdateNominalSkill(FWizardId Wizard) override;
    void ApplyGoldIncome(FWizardId Wizard, int Gold) override;
    void ApplyMagicIncome(FWizardId Wizard, const FMagicIncome & Income) override;
    void PayUpkeep(FWizardId Wizard, int Gold, int Mana) override;
    void LimitReserves() override;

    void TakeOver(const std::vector<FWizard> & NewWizards) override;
    void Overwrite(const FWizard & Wizard) override;

    void Serialize(FArchive & Archive) override;

private:
    // The wizard to change. An unknown ID is a bug of the caller: then the change goes to nobody.
    FWizard & Change(FWizardId Wizard);
    bool Exists(FWizardId Wizard) const;
    bool HasDuplicateIds() const;
    FMagicIncome SplitPower(const FWizard & Owner, const FMagicIncomeInput & Input) const;

    // A negative number (no spell is being researched) gives a spell without realm and category.
    FSpellInfo GetSpellInfo(ESpell Spell) const;

    const FSpellTable & Spells;
    FIdGenerator & Ids;

    std::vector<FWizard> Wizards;
    FWizard Nobody;
};

#endif // WIZARDS_WIZARD_SUBSYSTEM_H
