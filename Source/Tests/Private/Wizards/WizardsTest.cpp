#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "GameDefs.h"
#include "IWizards.h"

namespace
{

// One spell per realm, and one for each category that matters.
constexpr ESpell NatureSpell = ESpell::EarthToMud;
constexpr ESpell NatureSummon = ESpell::WarBears;
constexpr ESpell SorcerySpell = ESpell::ResistMagic;
constexpr ESpell ChaosSpell = ESpell::WarpWood;
constexpr ESpell LifeSpell = ESpell::Bless;
constexpr ESpell DeathSpell = ESpell::DarkRituals;
constexpr ESpell ArcaneSpell = ESpell::DispelMagic;
constexpr ESpell ArcaneSummon = ESpell::MagicSpirit;
constexpr ESpell CraftingSpell = ESpell::EnchantItem;

FSpellTable MakeSpells()
{
    FSpellTable Spells(static_cast<size_t>(ToIndex(ESpell::Count)), FSpellInfo{sbr_NONE, scc_Special_Spell});
    const auto Set = [&Spells](ESpell Spell, int Realm, int Category) { Spells[static_cast<size_t>(ToIndex(Spell))] = {Realm, Category}; };
    Set(NatureSpell, sbr_Nature, scc_Battlefield_Spell);
    Set(NatureSummon, sbr_Nature, scc_Summoning);
    Set(SorcerySpell, sbr_Sorcery, scc_Unit_Enchantment);
    Set(ChaosSpell, sbr_Chaos, scc_Special_Spell);
    Set(LifeSpell, sbr_Life, scc_Unit_Enchantment);
    Set(DeathSpell, sbr_Death, scc_City_Enchantment_Positive);
    Set(ArcaneSpell, sbr_Arcane, scc_Dispels);
    Set(ArcaneSummon, sbr_Arcane, scc_Summoning);
    Set(CraftingSpell, sbr_Arcane, scc_Crafting_Spell);
    return Spells;
}

using FPairs = std::vector<std::pair<int, int>>;

FNodePower MakeNode(ENodeType Type, int Power)
{
    FNodePower Node;
    Node.Type = Type;
    Node.Power = Power;
    return Node;
}

FPowerInput WithMagicStrength(int MagicStrength)
{
    FPowerInput Input;
    Input.MagicStrength = MagicStrength;
    return Input;
}

class FWizardsTest : public testing::Test
{
protected:
    FWizardId Add(const FWizard & Wizard) { return Wizards->Add(Wizard); }

    FWizardId AddWithRetort(ERetort Retort)
    {
        const FWizardId Id = Add(FWizard());
        Wizards->AddRetort(Id, Retort);
        return Id;
    }

    FWizardId AddWithReserves(int Gold, int Mana)
    {
        FWizard Wizard;
        Wizard.Gold = Gold;
        Wizard.Mana = Mana;
        return Add(Wizard);
    }

    FWizardId AddWithBooks(int Count)
    {
        FWizard Wizard;
        Wizard.Books.fill(Count);
        return Add(Wizard);
    }

    std::pair<int, int> GetReserves(FWizardId Id) const { return {Wizards->Get(Id).Gold, Wizards->Get(Id).Mana}; }

    // The power of a wizard with one node
    int GetPowerOf(FWizardId Id, const FNodePower & Node, FPowerInput Input)
    {
        Input.Nodes = {Node};
        Input.Nodes.front().Owner = Id;
        Input.Wizards.push_back({Id});
        Wizards->UpdatePower(Input);
        return Wizards->Get(Id).Power;
    }

    const FSpellTable Spells = MakeSpells();
    FIdGenerator Ids;
    std::unique_ptr<IWizards> Wizards = CreateWizards(Spells, Ids);
};

std::vector<uint8_t> Save(IWizards & Wizards)
{
    FArchive Archive;
    Wizards.Serialize(Archive);
    EXPECT_FALSE(Archive.HasError());
    return Archive.GetData();
}

bool Load(const std::vector<uint8_t> & Data, IWizards & Wizards)
{
    FArchive Archive(Data);
    Wizards.Serialize(Archive);
    return !Archive.HasError();
}

// A save as Serialize() writes it, but with wizards that Add() would never make.
std::vector<uint8_t> SaveUnchecked(std::vector<FWizard> Wizards)
{
    FArchive Archive;
    Archive.Block("Wizards", 1, [&] { Archive << Wizards; });
    return Archive.GetData();
}

} // namespace


TEST_F(FWizardsTest, KeepsTheOrderAndGivesIds)
{
    FWizard Merlin;
    Merlin.Id = FWizardId(99);
    Merlin.Name = "Merlin";
    const FWizardId First = Add(Merlin);
    const FWizardId Second = Add(FWizard());

    EXPECT_EQ(Wizards->GetAll(), (std::vector<FWizardId>{First, Second}));
    EXPECT_EQ(Wizards->Get(First).Id, First);
    EXPECT_NE(First, FWizardId(99));
    EXPECT_EQ(Wizards->Get(First).Name, "Merlin");
}


TEST_F(FWizardsTest, GoldAndManaStopAtTheLimitButNotAtZero)
{
    const FWizardId Id = AddWithReserves(100, 200);
    Wizards->AddGold(Id, 50);
    Wizards->AddMana(Id, -50);
    EXPECT_EQ(GetReserves(Id), std::pair(150, 150));

    Wizards->AddGold(Id, -200);
    Wizards->AddMana(Id, -151);
    EXPECT_EQ(GetReserves(Id), std::pair(-50, -1));

    Wizards->AddGold(Id, 30050);
    Wizards->AddMana(Id, 30002);
    EXPECT_EQ(GetReserves(Id), std::pair(30000, 30000));
}


TEST_F(FWizardsTest, AReserveAboveTheLimitIsOnlyCutByAGain)
{
    const FWizardId Id = AddWithReserves(31000, 31000);
    Wizards->AddGold(Id, 0);
    Wizards->AddMana(Id, -10);
    EXPECT_EQ(GetReserves(Id), std::pair(31000, 30990));

    Wizards->AddGold(Id, 1);
    Wizards->AddMana(Id, 1);
    EXPECT_EQ(GetReserves(Id), std::pair(30000, 30000));
}


TEST_F(FWizardsTest, ChangesOnlyTheGivenWizard)
{
    const FWizardId Id = Add(FWizard());
    const FWizardId Other = Add(FWizard());

    Wizards->AddFame(Id, 5);
    Wizards->AddFame(Id, -8);
    Wizards->AddSkillPoints(Id, 100000);
    Wizards->AddVolcanoes(Id, 2);
    Wizards->AddBook(Id, sbr_Death);
    Wizards->AddBook(Id, sbr_Death);
    Wizards->AddRetort(Id, ERetort::Artificer);
    Wizards->SetSpellState(Id, ESpell::EarthToMud, ESpellState::Known);
    Wizards->SetSpellState(Id, ESpell::SpellOfReturn, ESpellState::Researchable);
    Wizards->SetSkillLeft(Id, 17);

    const FWizard & Wizard = Wizards->Get(Id);
    EXPECT_EQ(Wizard.Fame, -3);
    EXPECT_EQ(Wizard.SkillPoints, 100000);
    EXPECT_EQ(Wizard.Volcanoes, 2);
    EXPECT_EQ(Wizard.Books, (std::array<int, NUM_MAGIC_TYPES>{0, 0, 0, 0, 2}));
    EXPECT_TRUE(Wizard.HasRetort(ERetort::Artificer));
    EXPECT_EQ(std::count(Wizard.Retorts.begin(), Wizard.Retorts.end(), true), 1);
    EXPECT_EQ(Wizard.GetSpellState(ESpell::EarthToMud), ESpellState::Known);
    EXPECT_EQ(Wizard.GetSpellState(ESpell::SpellOfReturn), ESpellState::Researchable);
    EXPECT_EQ(Wizard.SkillLeft, 17);

    FWizard Untouched;
    Untouched.Id = Other;
    EXPECT_EQ(SaveUnchecked({Wizards->Get(Other)}), SaveUnchecked({Untouched}));
}


TEST_F(FWizardsTest, PowerSharesMustBePercentages)
{
    const FWizardId Id = Add(FWizard());
    for(const FPowerShares & Shares : {FPowerShares{0, 0, 100}, FPowerShares{100, 0, 0}, FPowerShares{10, 20, 30}, FPowerShares{0, 0, 0}})
    {
        EXPECT_EQ(Wizards->SetPowerShares(Id, Shares), EActionResult::Done);
        EXPECT_EQ(Wizards->Get(Id).Shares, Shares);
    }

    const FPowerShares Before = Wizards->Get(Id).Shares;
    for(const FPowerShares & Shares : {FPowerShares{-1, 50, 50}, FPowerShares{50, -1, 50}, FPowerShares{50, 50, -1}, FPowerShares{101, 0, 0},
        FPowerShares{0, 101, 0}, FPowerShares{0, 0, 101}, FPowerShares{34, 33, 34}})
    {
        EXPECT_EQ(Wizards->SetPowerShares(Id, Shares), EActionResult::NotPossible);
        EXPECT_EQ(Wizards->Get(Id).Shares, Before);
    }
}


TEST_F(FWizardsTest, TaxRateIsZeroToSix)
{
    const FWizardId Id = Add(FWizard());
    for(int Rate = 0; Rate <= 6; Rate++)
    {
        EXPECT_EQ(Wizards->SetTaxRate(Id, Rate), EActionResult::Done);
        EXPECT_EQ(Wizards->Get(Id).TaxRate, Rate);
    }
    EXPECT_EQ(Wizards->SetTaxRate(Id, 7), EActionResult::NotPossible);
    EXPECT_EQ(Wizards->SetTaxRate(Id, -1), EActionResult::NotPossible);
    EXPECT_EQ(Wizards->Get(Id).TaxRate, 6);
}


TEST_F(FWizardsTest, ExchangeLosesHalfWithoutAlchemy)
{
    const FWizardId Id = AddWithReserves(100, 100);
    EXPECT_EQ(Wizards->ExchangeGoldForMana(Id, 51), EActionResult::Done);
    EXPECT_EQ(GetReserves(Id), std::pair(49, 125));
    EXPECT_EQ(Wizards->ExchangeManaForGold(Id, 125), EActionResult::Done);
    EXPECT_EQ(GetReserves(Id), std::pair(111, 0));

    Wizards->AddRetort(Id, ERetort::Alchemy);
    EXPECT_EQ(Wizards->ExchangeGoldForMana(Id, 111), EActionResult::Done);
    EXPECT_EQ(GetReserves(Id), std::pair(0, 111));
    EXPECT_EQ(Wizards->ExchangeManaForGold(Id, 11), EActionResult::Done);
    EXPECT_EQ(GetReserves(Id), std::pair(11, 100));
}


TEST_F(FWizardsTest, ExchangeRefusesWhatIsNotThere)
{
    const FWizardId Id = AddWithReserves(100, 50);
    EXPECT_EQ(Wizards->ExchangeGoldForMana(Id, 101), EActionResult::NotEnoughGold);
    EXPECT_EQ(Wizards->ExchangeManaForGold(Id, 51), EActionResult::NotEnoughMana);
    EXPECT_EQ(Wizards->ExchangeGoldForMana(Id, -1), EActionResult::NotPossible);
    EXPECT_EQ(Wizards->ExchangeManaForGold(Id, -1), EActionResult::NotPossible);
    EXPECT_EQ(Wizards->ExchangeGoldForMana(Id, 0), EActionResult::Done);
    EXPECT_EQ(GetReserves(Id), std::pair(100, 50));
}


TEST_F(FWizardsTest, ExchangeStopsAtTheLimit)
{
    const FWizardId Id = AddWithReserves(500, 29900);
    EXPECT_EQ(Wizards->ExchangeGoldForMana(Id, 500), EActionResult::Done);
    EXPECT_EQ(GetReserves(Id), std::pair(0, 30000));
}


TEST_F(FWizardsTest, ActionsRefuseUnknownWizards)
{
    const FWizardId Unknown(1000);
    EXPECT_EQ(Wizards->SetPowerShares(Unknown, FPowerShares()), EActionResult::NotPossible);
    EXPECT_EQ(Wizards->SetTaxRate(Unknown, 1), EActionResult::NotPossible);
    EXPECT_EQ(Wizards->ExchangeGoldForMana(Unknown, 0), EActionResult::NotPossible);
    EXPECT_EQ(Wizards->ExchangeManaForGold(FWizardId(), 0), EActionResult::NotPossible);
}


TEST_F(FWizardsTest, CastingSkillGrowsSlowerAndSlower)
{
    const FWizardId Id = Add(FWizard());
    const FWizardId Archmage = AddWithRetort(ERetort::Archmage);
    int Points = 0;
    for(const auto & [Total, Skill] : FPairs{{0, 0}, {1, 1}, {2, 1}, {3, 2}, {6, 2}, {7, 3}, {12, 3}, {13, 4}, {9900, 99}, {9901, 100}})
    {
        Wizards->AddSkillPoints(Id, Total - Points);
        Wizards->AddSkillPoints(Archmage, Total - Points);
        Points = Total;
        EXPECT_EQ(Wizards->GetCastingSkill(Id), Skill) << Total;
        EXPECT_EQ(Wizards->GetCastingSkill(Archmage), Skill + 10) << Total;
    }

    Wizards->UpdateNominalSkill(Archmage);
    EXPECT_EQ(Wizards->Get(Archmage).NominalSkill, 110);
    EXPECT_EQ(Wizards->Get(Id).NominalSkill, 0);
}


TEST_F(FWizardsTest, BooksHelpFromTheEighthOn)
{
    for(const auto & [Books, Percent] : FPairs{{0, 0}, {7, 0}, {8, 10}, {11, 40}, {13, 60}})
    {
        const FWizardId Id = AddWithBooks(Books);
        for(const ESpell Spell : {NatureSpell, SorcerySpell, ChaosSpell, LifeSpell, DeathSpell})
        {
            EXPECT_EQ(Wizards->GetResearchBonus(Id, Spell), Percent);
            EXPECT_EQ(Wizards->GetCastingCostReduction(Id, Spell), Percent);
        }
        EXPECT_EQ(Wizards->GetResearchBonus(Id, ArcaneSpell), 0);
        EXPECT_EQ(Wizards->GetCastingCostReduction(Id, ArcaneSpell), 0);
    }
}


// Every retort with every kind of spell. What is not listed gives nothing.
TEST_F(FWizardsTest, RetortsThatHelpWithSpells)
{
    struct FBonus
    {
        ERetort Retort;
        std::vector<ESpell> Spells;
        int Research;
        int Casting;
    };
    const std::vector<ESpell> AllSpells = {NatureSpell, NatureSummon, SorcerySpell, ChaosSpell, LifeSpell, DeathSpell, ArcaneSpell, ArcaneSummon, CraftingSpell};
    const std::vector<FBonus> Bonuses =
    {
        {ERetort::NatureMastery, {NatureSpell, NatureSummon}, 15, 15},
        {ERetort::SorceryMastery, {SorcerySpell}, 15, 15},
        {ERetort::ChaosMastery, {ChaosSpell}, 15, 15},
        {ERetort::Runemaster, {ArcaneSpell, ArcaneSummon, CraftingSpell}, 25, 25},
        {ERetort::Conjurer, {NatureSummon, ArcaneSummon}, 25, 25},
        {ERetort::Artificer, {CraftingSpell}, 0, 50},
        {ERetort::SageMaster, AllSpells, 25, 0}
    };

    for(int Index = 0; Index < NUM_RETORTS; Index++)
    {
        const ERetort Retort = static_cast<ERetort>(Index);
        const FWizardId Id = AddWithRetort(Retort);
        const auto Bonus = std::find_if(Bonuses.begin(), Bonuses.end(), [Retort](const FBonus & Candidate) { return Candidate.Retort == Retort; });
        for(const ESpell Spell : AllSpells)
        {
            const bool bHelps = (Bonus != Bonuses.end()) && (std::count(Bonus->Spells.begin(), Bonus->Spells.end(), Spell) > 0);
            EXPECT_EQ(Wizards->GetResearchBonus(Id, Spell), bHelps ? Bonus->Research : 0) << Index << " " << ToIndex(Spell);
            EXPECT_EQ(Wizards->GetCastingCostReduction(Id, Spell), bHelps ? Bonus->Casting : 0) << Index << " " << ToIndex(Spell);
        }
    }
}


TEST_F(FWizardsTest, SpellBonusesAddUpWithoutALimit)
{
    const FWizardId Id = AddWithBooks(13);
    for(const ERetort Retort : {ERetort::NatureMastery, ERetort::Conjurer, ERetort::SageMaster, ERetort::Runemaster, ERetort::Artificer})
    {
        Wizards->AddRetort(Id, Retort);
    }
    EXPECT_EQ(Wizards->GetResearchBonus(Id, NatureSummon), 60 + 15 + 25 + 25);
    EXPECT_EQ(Wizards->GetCastingCostReduction(Id, NatureSummon), 60 + 15 + 25);
    EXPECT_EQ(Wizards->GetCastingCostReduction(Id, CraftingSpell), 25 + 50);
}


TEST_F(FWizardsTest, ASpellThatDoesNotExistHasNoRealm)
{
    const FWizardId Id = AddWithBooks(13);
    Wizards->AddRetort(Id, ERetort::Conjurer);
    Wizards->AddRetort(Id, ERetort::SageMaster);
    for(const ESpell Spell : {static_cast<ESpell>(-3), ESpell::Count})
    {
        EXPECT_EQ(Wizards->GetResearchBonus(Id, Spell), 25);
        EXPECT_EQ(Wizards->GetCastingCostReduction(Id, Spell), 0);
    }
}


TEST_F(FWizardsTest, GoldIncome)
{
    EXPECT_EQ(Wizards->GetGoldIncome({.TownGold = 50, .TownFood = 8, .NormalUnits = 7, .NobleHeroes = 0}), 55);
    EXPECT_EQ(Wizards->GetGoldIncome({.TownGold = 50, .TownFood = 8, .NormalUnits = 30, .NobleHeroes = 2}), 70);
    EXPECT_EQ(Wizards->GetGoldIncome({.TownGold = -90, .TownFood = 0, .NormalUnits = 0, .NobleHeroes = 1}), -80);
}


TEST_F(FWizardsTest, GoldIncomeStopsAtTheLimitAndAtZero)
{
    const FWizardId Id = AddWithReserves(31990, 0);
    Wizards->ApplyGoldIncome(Id, 10);
    EXPECT_EQ(Wizards->Get(Id).Gold, 32000);
    Wizards->ApplyGoldIncome(Id, 1);
    EXPECT_EQ(Wizards->Get(Id).Gold, 32000);
    Wizards->ApplyGoldIncome(Id, -31999);
    EXPECT_EQ(Wizards->Get(Id).Gold, 1);
    Wizards->ApplyGoldIncome(Id, -2);
    EXPECT_EQ(Wizards->Get(Id).Gold, 0);
}


TEST_F(FWizardsTest, MagicIncomeIsSplitByShares)
{
    FWizard Wizard;
    Wizard.Power = 101;
    Wizard.Shares = {33, 34, 33};
    const FWizardId Id = Add(Wizard);
    EXPECT_EQ(Wizards->GetMagicIncome(Id, {.Research = LifeSpell}), (FMagicIncome{.Mana = 33, .Research = 35, .Skill = 33}));
    EXPECT_EQ(Wizards->GetMagicIncome(Id, {.ExtraResearch = 5, .Research = LifeSpell}), (FMagicIncome{.Mana = 33, .Research = 40, .Skill = 33}));
    EXPECT_EQ(Wizards->GetMagicIncome(Id, {.ExtraResearch = 5, .Research = LifeSpell, .bIsBanished = true}), FMagicIncome());
}


TEST_F(FWizardsTest, WhatNobodyWantsGoesToSkillOrMana)
{
    FWizard Wizard;
    Wizard.Power = 101;
    Wizard.Shares = {.Mana = 60, .Research = 0, .Skill = 40};
    EXPECT_EQ(Wizards->GetMagicIncome(Add(Wizard), {}), (FMagicIncome{.Mana = 61, .Research = 0, .Skill = 40}));
    Wizard.Shares = {.Mana = 50, .Research = 0, .Skill = 20};
    EXPECT_EQ(Wizards->GetMagicIncome(Add(Wizard), {}), (FMagicIncome{.Mana = 51, .Research = 0, .Skill = 50}));
    Wizard.Shares = {.Mana = 50, .Research = 0, .Skill = 0};
    EXPECT_EQ(Wizards->GetMagicIncome(Add(Wizard), {}), (FMagicIncome{.Mana = 101, .Research = 0, .Skill = 0}));

    // Rounded up twice, so there is less than nothing for research.
    Wizard.Shares = {.Mana = 50, .Research = 0, .Skill = 50};
    EXPECT_EQ(Wizards->GetMagicIncome(Add(Wizard), {}), (FMagicIncome{.Mana = 51, .Research = 0, .Skill = 51}));
    EXPECT_EQ(Wizards->GetMagicIncome(Add(Wizard), {.ExtraResearch = 4}), (FMagicIncome{.Mana = 51, .Research = 3, .Skill = 51}));
}


TEST_F(FWizardsTest, ManaFocusingAndResearchBonus)
{
    FWizard Wizard;
    Wizard.Power = 100;
    Wizard.Shares = {.Mana = 50, .Research = 50, .Skill = 0};
    const FWizardId Id = Add(Wizard);
    Wizards->AddRetort(Id, ERetort::ManaFocusing);
    Wizards->AddRetort(Id, ERetort::SageMaster);
    EXPECT_EQ(Wizards->GetMagicIncome(Id, {.ExtraResearch = 11, .Research = LifeSpell}), (FMagicIncome{.Mana = 62, .Research = 76, .Skill = 0}));
}


TEST_F(FWizardsTest, MagicIncomeWrapsAroundAsIn16Bits)
{
    FWizard Wizard;
    Wizard.Power = 32767;
    Wizard.Shares = {.Mana = 0, .Research = 100, .Skill = 0};
    const FWizardId Id = Add(Wizard);
    EXPECT_EQ(Wizards->GetMagicIncome(Id, {}).Research, 32767);
    EXPECT_EQ(Wizards->GetMagicIncome(Id, {.ExtraResearch = 1}).Research, 0);

    Wizard.Shares = {.Mana = 100, .Research = 0, .Skill = 0};
    const FWizardId Focusing = Add(Wizard);
    Wizards->AddRetort(Focusing, ERetort::ManaFocusing);
    EXPECT_EQ(Wizards->GetMagicIncome(Focusing, {}).Mana, 0);
}


TEST_F(FWizardsTest, MagicIncomeStopsAtTheLimit)
{
    const FWizardId Id = AddWithReserves(0, 31990);
    const FWizardId Archmage = AddWithRetort(ERetort::Archmage);
    Wizards->ApplyMagicIncome(Id, {.Mana = 11, .Research = 1000, .Skill = 7});
    Wizards->ApplyMagicIncome(Archmage, {.Mana = 11, .Research = 1000, .Skill = 7});
    EXPECT_EQ(Wizards->Get(Id).Mana, 32000);
    EXPECT_EQ(Wizards->Get(Id).SkillPoints, 7);
    EXPECT_EQ(Wizards->Get(Archmage).Mana, 11);
    EXPECT_EQ(Wizards->Get(Archmage).SkillPoints, 10);
}


TEST_F(FWizardsTest, UpkeepStopsAtZero)
{
    const FWizardId Id = AddWithReserves(100, 100);
    Wizards->PayUpkeep(Id, 40, 100);
    EXPECT_EQ(GetReserves(Id), std::pair(60, 0));
    Wizards->PayUpkeep(Id, 61, 1);
    EXPECT_EQ(GetReserves(Id), std::pair(0, 0));
}


TEST_F(FWizardsTest, ReservesAreCutAtTheEndOfTheTurn)
{
    const FWizardId Rich = AddWithReserves(32000, 30001);
    const FWizardId Poor = AddWithReserves(-5, 30000);
    Wizards->LimitReserves();
    EXPECT_EQ(GetReserves(Rich), std::pair(30000, 30000));
    EXPECT_EQ(GetReserves(Poor), std::pair(-5, 30000));
}


TEST_F(FWizardsTest, NodePowerDependsOnMagicStrength)
{
    const FWizardId Id = Add(FWizard());
    const FNodePower Node = MakeNode(ENodeType::Chaos, 15);
    EXPECT_EQ(GetPowerOf(Id, Node, WithMagicStrength(0)), 7);
    EXPECT_EQ(GetPowerOf(Id, Node, WithMagicStrength(1)), 15);
    EXPECT_EQ(GetPowerOf(Id, Node, WithMagicStrength(2)), 22);
}


TEST_F(FWizardsTest, ConjunctionsAreAppliedOneAfterTheOther)
{
    const auto WithConjunctions = [](bool bSorcery, bool bNature, bool bChaos)
    {
        FPowerInput Input = WithMagicStrength(1);
        Input.Conjunctions = {bSorcery, bNature, bChaos};
        return Input;
    };
    const FWizardId Id = Add(FWizard());
    const FNodePower Sorcery = MakeNode(ENodeType::Sorcery, 15);
    const FNodePower Nature = MakeNode(ENodeType::Nature, 15);
    const FNodePower Chaos = MakeNode(ENodeType::Chaos, 15);

    EXPECT_EQ(GetPowerOf(Id, Sorcery, WithConjunctions(true, false, false)), 30);
    EXPECT_EQ(GetPowerOf(Id, Nature, WithConjunctions(true, false, false)), 7);
    EXPECT_EQ(GetPowerOf(Id, Nature, WithConjunctions(false, true, false)), 30);
    EXPECT_EQ(GetPowerOf(Id, Chaos, WithConjunctions(false, false, true)), 30);

    // Chaos comes first and nature last, so chaos nodes are doubled before they are halved, and nature nodes after.
    EXPECT_EQ(GetPowerOf(Id, Chaos, WithConjunctions(true, false, true)), 15);
    EXPECT_EQ(GetPowerOf(Id, Sorcery, WithConjunctions(true, false, true)), 14);
    EXPECT_EQ(GetPowerOf(Id, Nature, WithConjunctions(true, true, true)), 6);
}


TEST_F(FWizardsTest, MasteriesDoubleTheirNodes)
{
    const FNodePower Sorcery = MakeNode(ENodeType::Sorcery, 10);
    const FNodePower Nature = MakeNode(ENodeType::Nature, 10);
    const FNodePower Chaos = MakeNode(ENodeType::Chaos, 10);
    for(int Index = 0; Index < NUM_RETORTS; Index++)
    {
        const ERetort Retort = static_cast<ERetort>(Index);
        const FWizardId Id = AddWithRetort(Retort);
        const bool bAll = (Retort == ERetort::NodeMastery);
        EXPECT_EQ(GetPowerOf(Id, Sorcery, WithMagicStrength(1)), (bAll || (Retort == ERetort::SorceryMastery)) ? 20 : 10) << Index;
        EXPECT_EQ(GetPowerOf(Id, Nature, WithMagicStrength(1)), (bAll || (Retort == ERetort::NatureMastery)) ? 20 : 10) << Index;
        EXPECT_EQ(GetPowerOf(Id, Chaos, WithMagicStrength(1)), (bAll || (Retort == ERetort::ChaosMastery)) ? 20 : 10) << Index;
    }

    const FWizardId Both = AddWithRetort(ERetort::NodeMastery);
    Wizards->AddRetort(Both, ERetort::ChaosMastery);
    EXPECT_EQ(GetPowerOf(Both, Chaos, WithMagicStrength(1)), 40);
}


TEST_F(FWizardsTest, PowerOfEverythingTogether)
{
    FWizard Wizard;
    Wizard.Volcanoes = 3;
    const FWizardId First = Add(Wizard);
    const FWizardId Second = Add(Wizard);

    FPowerInput Input = WithMagicStrength(1);
    Input.Nodes =
    {
        {.Owner = First, .Type = ENodeType::Chaos, .Power = 10},
        {.Owner = First, .Type = ENodeType::Nature, .Power = 9},
        {.Owner = First, .Type = ENodeType::Sorcery, .Power = 20, .bIsWarped = true},
        {.Owner = FWizardId(), .Type = ENodeType::Sorcery, .Power = 20},
        {.Owner = Second, .Type = ENodeType::Sorcery, .Power = 20, .bIsWarped = true}
    };
    Input.Wizards = {{.Wizard = First, .TownPower = 7, .NodePercent = 150}, {.Wizard = Second, .TownPower = 1}};

    // The percentage is only for the nodes: (10 + 9 - 5) * 1.5
    Wizards->UpdatePower(Input);
    EXPECT_EQ(Wizards->Get(First).Power, 21 + 7 + 3);
    EXPECT_EQ(Wizards->Get(Second).Power, 0);

    Input.Wizards[1].TownPower = 4;
    Input.Wizards[0].bIsBanished = true;
    Wizards->UpdatePower(Input);
    EXPECT_EQ(Wizards->Get(First).Power, 0);
    EXPECT_EQ(Wizards->Get(Second).Power, 2);

    Input.Wizards[0].bIsBanished = false;
    Input.bManaShort = true;
    Wizards->UpdatePower(Input);
    EXPECT_EQ(Wizards->Get(First).Power, 0);
    EXPECT_EQ(Wizards->Get(Second).Power, 0);
}


TEST_F(FWizardsTest, PowerWrapsAroundAsIn16Bits)
{
    FPowerInput Input = WithMagicStrength(1);
    Input.Nodes = {MakeNode(ENodeType::Chaos, 40000)};
    Input.Nodes.front().Owner = Add(FWizard());
    Input.Wizards = {{.Wizard = Input.Nodes.front().Owner, .NodePercent = 50}};
    Wizards->UpdatePower(Input);
    EXPECT_EQ(Wizards->Get(Input.Wizards.front().Wizard).Power, 0);
}


TEST_F(FWizardsTest, LoadsWhatWasSaved)
{
    FWizard Merlin;
    Merlin.Name = "Merlin";
    Merlin.Portrait = 1;
    Merlin.Banner = 2;
    Merlin.Books = {1, 2, 3, 4, 5};
    Merlin.Gold = -3;
    Merlin.Mana = 32000;
    Merlin.Fame = -7;
    Merlin.TaxRate = 6;
    Merlin.Power = 77;
    Merlin.Shares = {10, 20, 70};
    Merlin.Volcanoes = 4;
    Merlin.SkillPoints = 123456;
    Merlin.NominalSkill = 55;
    Merlin.SkillLeft = -12;
    const FWizardId First = Add(Merlin);
    Add(FWizard());
    Wizards->AddRetort(First, ERetort::Channeler);
    Wizards->SetSpellState(First, ESpell::DemonLord, ESpellState::Known);

    const std::vector<uint8_t> Data = Save(*Wizards);
    const std::unique_ptr<IWizards> Loaded = CreateWizards(Spells, Ids);
    Loaded->Add(FWizard());
    ASSERT_TRUE(Load(Data, *Loaded));

    EXPECT_EQ(Loaded->GetAll(), Wizards->GetAll());
    EXPECT_EQ(Save(*Loaded), Data);
    const FWizard & Wizard = Loaded->Get(First);
    EXPECT_EQ(Wizard.Name, "Merlin");
    EXPECT_EQ(Wizard.Books, Merlin.Books);
    EXPECT_EQ(Wizard.Shares, Merlin.Shares);
    EXPECT_TRUE(Wizard.HasRetort(ERetort::Channeler));
    EXPECT_EQ(Wizard.GetSpellState(ESpell::DemonLord), ESpellState::Known);
    EXPECT_EQ((std::vector<int>{Wizard.Portrait, Wizard.Banner, Wizard.Gold, Wizard.Mana, Wizard.Fame, Wizard.TaxRate, Wizard.Power, Wizard.Volcanoes}),
        (std::vector<int>{1, 2, -3, 32000, -7, 6, 77, 4}));
    EXPECT_EQ((std::vector<int>{Wizard.SkillPoints, Wizard.NominalSkill, Wizard.SkillLeft}), (std::vector<int>{123456, 55, -12}));
}


TEST_F(FWizardsTest, RefusesDamagedSaves)
{
    Add(FWizard());
    Add(FWizard());
    const std::vector<uint8_t> Good = Save(*Wizards);
    for(size_t Size = 0; Size < Good.size(); Size++)
    {
        EXPECT_FALSE(Load(std::vector<uint8_t>(Good.begin(), Good.begin() + static_cast<std::ptrdiff_t>(Size)), *Wizards)) << Size;
    }
    for(size_t Position = 0; Position < Good.size(); Position++)
    {
        std::vector<uint8_t> Damaged = Good;
        Damaged[Position] = static_cast<uint8_t>(Damaged[Position] ^ 0x81);
        EXPECT_FALSE(Load(Damaged, *Wizards)) << Position;
    }
}


TEST_F(FWizardsTest, RefusesImpossibleValues)
{
    FWizard Good;
    Good.Id = FWizardId(1);
    FWizard Other;
    Other.Id = FWizardId(2);
    EXPECT_TRUE(Load(SaveUnchecked({Good, Other}), *Wizards));

    FWizard Bad = Other;
    Bad.Id = Good.Id;
    EXPECT_FALSE(Load(SaveUnchecked({Good, Bad}), *Wizards));
    Bad.Id = FWizardId();
    EXPECT_FALSE(Load(SaveUnchecked({Good, Bad}), *Wizards));
    for(const int Rate : {-1, 7})
    {
        Bad = Other;
        Bad.TaxRate = Rate;
        EXPECT_FALSE(Load(SaveUnchecked({Good, Bad}), *Wizards));
    }
    Bad = Other;
    Bad.Spells[5] = ESpellState::Count;
    EXPECT_FALSE(Load(SaveUnchecked({Good, Bad}), *Wizards));
}
