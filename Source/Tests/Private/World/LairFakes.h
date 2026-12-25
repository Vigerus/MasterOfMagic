// What lairs need from other modules, without any rules. Every change goes into one log, so a test can check the order.

#ifndef TESTS_LAIR_FAKES_H
#define TESTS_LAIR_FAKES_H

#include <deque>
#include <optional>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "BattleSubsystem.h"
#include "ISpells.h"
#include "IWizards.h"
#include "IDecisionMaker.h"
#include "RandomGenerator.h"

#include "Support/EmptyModules.h"

namespace LairFakes
{

using FCallLog = std::vector<std::string>;

// Gives the rolls of the test, and fails when there are more.
class FScriptedRandom final : public IRandom
{
public:
    std::deque<int> Rolls;

    int Roll(int Sides) override
    {
        if(Rolls.empty())
        {
            ADD_FAILURE() << "unexpected roll of " << Sides;
            return 1;
        }
        const int Result = Rolls.front();
        Rolls.pop_front();
        EXPECT_LE(Result, Sides);
        return Result;
    }
};


class FFakeWizards final : public IWizards
{
public:
    explicit FFakeWizards(FCallLog & InLog) : Log(InLog) {}

    FWizard Wizard;

    FWizardId Add(const FWizard &) override { return Wizard.Id; }
    std::vector<FWizardId> GetAll() const override { return {Wizard.Id}; }
    const FWizard & Get(FWizardId) const override { return Wizard; }

    void AddGold(FWizardId, int Amount) override { Log.push_back("gold " + std::to_string(Amount)); }
    void AddMana(FWizardId, int Amount) override { Log.push_back("mana " + std::to_string(Amount)); }
    void AddRetort(FWizardId, ERetort Retort) override
    {
        Wizard.Retorts[static_cast<size_t>(ToIndex(Retort))] = true;
        Log.push_back("retort " + std::to_string(ToIndex(Retort)));
    }

    void AddFame(FWizardId, int) override { ADD_FAILURE(); }
    void AddSkillPoints(FWizardId, int) override { ADD_FAILURE(); }
    void AddVolcanoes(FWizardId, int) override { ADD_FAILURE(); }
    void AddBook(FWizardId, int) override { ADD_FAILURE() << "ISpells::GiveBook() also gives the spells"; }
    void SetSpellState(FWizardId, ESpell, ESpellState) override { ADD_FAILURE(); }
    void SetSkillLeft(FWizardId, int) override { ADD_FAILURE(); }
    EActionResult SetPowerShares(FWizardId, const FPowerShares &) override { return EActionResult::NotPossible; }
    EActionResult SetTaxRate(FWizardId, int) override { return EActionResult::NotPossible; }
    EActionResult ExchangeGoldForMana(FWizardId, int) override { return EActionResult::NotPossible; }
    EActionResult ExchangeManaForGold(FWizardId, int) override { return EActionResult::NotPossible; }
    int GetCastingSkill(FWizardId) const override { return 0; }
    int GetResearchBonus(FWizardId, ESpell) const override { return 0; }
    int GetCastingCostReduction(FWizardId, ESpell) const override { return 0; }
    int GetGoldIncome(const FGoldIncomeInput &) const override { return 0; }
    int GetResearchPoints(FWizardId, const FMagicIncomeInput &) const override { return 0; }
    FMagicIncome GetMagicIncome(FWizardId, const FMagicIncomeInput &) const override { return {}; }
    void UpdatePower(const FPowerInput &) override {}
    void UpdateNominalSkill(FWizardId) override {}
    void ApplyGoldIncome(FWizardId, int) override {}
    void ApplyMagicIncome(FWizardId, const FMagicIncome &) override {}
    void PayUpkeep(FWizardId, int, int) override {}
    void LimitReserves() override {}
    void TakeOver(const std::vector<FWizard> &) override { ADD_FAILURE(); }
    void Overwrite(const FWizard &) override { ADD_FAILURE(); }
    void Serialize(FArchive &) override {}

private:
    FCallLog & Log;
};


class FFakeUnits final : public FEmptyUnits
{
public:
    explicit FFakeUnits(FCallLog & InLog) : Log(InLog) {}

    int UnitsOnSquare = 1;
    bool bHasFreeHeroSlot = true;
    std::optional<EUnitType> Prisoner = EUnitType::HeroDwarf;
    std::optional<FMapPosition> PrisonerPosition;

    int CountAt(FMapPosition, FWizardId) const override { return UnitsOnSquare; }
    bool HasFreeHeroSlot(FWizardId) const override { return bHasFreeHeroSlot; }
    std::optional<EUnitType> PickPrisoner(FWizardId) override
    {
        Log.push_back("pick prisoner");
        return Prisoner;
    }
    std::optional<FUnitId> AddPrisoner(FWizardId, EUnitType Hero, FMapPosition Position) override
    {
        Log.push_back("prisoner " + std::to_string(ToIndex(Hero)));
        PrisonerPosition = Position;
        return std::nullopt;
    }

private:
    FCallLog & Log;
};


class FFakeItems final : public FEmptyItems
{
public:
    explicit FFakeItems(FCallLog & InLog) : Log(InLog) {}

    FItemId CreateRandom(int Power, FWizardId, int CostLimit) override
    {
        Log.push_back("item " + std::to_string(Power) + " " + std::to_string(CostLimit));
        return FItemId(++LastId);
    }

private:
    FCallLog & Log;
    uint32_t LastId = 100;
};


class FFakeSpells final : public ISpells
{
public:
    FFakeSpells(FCallLog & InLog, FFakeWizards & InWizards) : Log(InLog), Wizards(InWizards) {}

    std::optional<ESpell> Reward = ESpell::EarthLore;

    ESpell GetResearch(FWizardId) const override { return ESpell::None; }
    bool IsBanished(FWizardId) const override { return false; }
    std::optional<ESpell> RollReward(FWizardId, int Rarity) override
    {
        Log.push_back("roll spell " + std::to_string(Rarity));
        return Reward;
    }
    void Learn(FWizardId, ESpell Spell) override { Log.push_back("learn " + std::to_string(ToIndex(Spell))); }
    void GiveBook(FWizardId, int Realm) override
    {
        Wizards.Wizard.Books[static_cast<size_t>(Realm)]++;
        Log.push_back("book " + std::to_string(Realm));
    }
    void Serialize(FArchive &) override {}

private:
    FCallLog & Log;
    FFakeWizards & Wizards;
};


// What the battle was asked for, and what it answers
struct FPreparedFight
{
    FMonsterBattleResult Result{true, {}};
    std::vector<FMonsterGroup> Monsters;
};


class FFakeDecisionMaker final : public IDecisionMaker
{
public:
    explicit FFakeDecisionMaker(FCallLog & InLog) : Log(InLog) {}

    bool bEnters = true;
    bool bAcceptsPrisoner = true;
    std::optional<FLairQuestion> LairQuestion;
    std::optional<FPrisonerQuestion> PrisonerQuestion;

    bool EnterLair(const FLairQuestion & Question) override
    {
        Log.push_back("ask");
        LairQuestion = Question;
        return bEnters;
    }
    bool AcceptPrisoner(const FPrisonerQuestion & Question) override
    {
        Log.push_back("ask prisoner");
        PrisonerQuestion = Question;
        return bAcceptsPrisoner;
    }
    bool BuyItem(const FItemOffer &) override { return false; }
    bool HireMercenaries(const FMercenaryOffer &) override { return false; }
    bool HireHero(const FHeroOffer &) override { return false; }
    std::string NameHero(const FHeroNameQuestion & Question) override { return Question.Name; }

private:
    FCallLog & Log;
};

} // namespace LairFakes

#endif // TESTS_LAIR_FAKES_H
