#include <algorithm>
#include <cstddef>
#include <deque>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "GameDefs.h"
#include "ILairs.h"
#include "World/LairFakes.h"

using namespace LairFakes;

namespace
{

const FWizardId Merlin(3);
const FLairId Cave(10);
const FMapPosition CavePosition{{20, 15}, EPlane::Myrror};

FSpecialReward Book(int Realm)
{
    return FSpecialReward{Realm, EMagePerk::None};
}

FSpecialReward Perk(EMagePerk Type)
{
    return FSpecialReward{sbr_NONE, Type};
}

int RollOf(EMagePerk Type)
{
    return ToIndex(Type) + 1;
}

FLairGuards Guards(EUnitType Type, int Count)
{
    return FLairGuards{Type, Count, Count};
}

FLair MakeCave()
{
    FLair Lair;
    Lair.Id = Cave;
    Lair.Type = ELairType::Cave;
    Lair.Position = CavePosition;
    Lair.bIsIntact = true;
    return Lair;
}

FLair MakeFree(uint32_t Id)
{
    FLair Lair;
    Lair.Id = FLairId(Id);
    return Lair;
}

} // namespace


// One wizard and a cave, on fakes. A test changes Lair before it calls Enter().
class FLairTest : public testing::Test
{
protected:
    FLairTest()
    {
        Wizards.Wizard.Id = Merlin;
        Handle = Events.Add([this](const FGameEvent & Event)
        {
            if(const FLairFound * NewFound = std::get_if<FLairFound>(&Event))
            {
                Log.push_back("event found");
                Found = *NewFound;
            }
            if(const FLairCleared * NewCleared = std::get_if<FLairCleared>(&Event))
            {
                Log.push_back("event cleared");
                Cleared = *NewCleared;
            }
            if(const FItemsFound * NewItems = std::get_if<FItemsFound>(&Event))
            {
                Log.push_back("event items " + std::to_string(NewItems->Items.size()));
            }
        });
    }

    std::unique_ptr<ILairs> Create(std::vector<FLair> Entries)
    {
        return CreateLairs(UnitTypes, Wizards, Units, Items, Spells, Battles, Rolls, Ids, Events, std::move(Entries));
    }

    // Enters the cave, and keeps in Lair how it looks afterwards.
    ELairResult Enter()
    {
        const std::unique_ptr<ILairs> Lairs = Create({Lair});
        const ELairResult Result = Lairs->Enter(Cave, Merlin, Decisions);
        Lair = Lairs->Find(Cave).value();
        EXPECT_TRUE(Rolls.Rolls.empty());
        return Result;
    }

    FLairReward EnterForReward()
    {
        EXPECT_EQ(Enter(), ELairResult::Won);
        EXPECT_TRUE(Cleared.has_value());
        return Cleared ? Cleared->Reward : FLairReward();
    }

    bool HasCalled(const std::string & Call) const { return std::find(Log.begin(), Log.end(), Call) != Log.end(); }

    // The cave has books or perks to give, and the wizard has a number of both. The books are Nature.
    void PrepareSpecials(int SpecialCount, int BookCount, std::vector<EMagePerk> Perks)
    {
        Lair.SpecialCount = SpecialCount;
        Wizards.Wizard.Books[sbr_Nature] = BookCount;
        for(const EMagePerk Type : Perks)
        {
            Wizards.Wizard.Perks.set(static_cast<size_t>(ToIndex(Type)));
        }
    }

    FLair Lair = MakeCave();

    FCallLog Log;
    std::optional<FLairFound> Found;
    std::optional<FLairCleared> Cleared;

    FUnitTypeTable UnitTypes;
    FFakeWizards Wizards{Log};
    FFakeUnits Units{Log};
    FFakeItems Items{Log};
    FFakeSpells Spells{Log, Wizards};
    FPreparedFight Fight;
    FSpellTable SpellTable;
    FScriptedRandom Rolls;
    UBattleSubsystem Battles{UnitTypes, SpellTable, Rolls, [this](FWizardId, FMapPosition, const std::vector<FMonsterGroup> & Monsters)
    {
        Log.push_back("fight");
        Fight.Monsters = Monsters;
        return Fight.Result;
    }};
    FFakeDecisionMaker Decisions{Log};
    FIdGenerator Ids;
    FGameEvents Events;
    FDelegateHandle Handle;
};


TEST_F(FLairTest, IsFoundOnlyWhileIntact)
{
    FLair ClearedLair = MakeCave();
    ClearedLair.Id = FLairId(9);
    ClearedLair.bIsIntact = false;
    const std::unique_ptr<ILairs> Lairs = Create({ClearedLair, Lair});

    EXPECT_EQ(Lairs->FindAt(CavePosition), Cave);
    EXPECT_FALSE(Lairs->FindAt(FMapPosition{CavePosition.Square, EPlane::Arcanus}).has_value());
    EXPECT_FALSE(Lairs->FindAt(FMapPosition{{21, 15}, EPlane::Myrror}).has_value());

    EXPECT_EQ(Lairs->Find(FLairId(9)), ClearedLair);
    EXPECT_FALSE(Lairs->Find(FLairId(11)).has_value());
    EXPECT_EQ(Lairs->GetAll(), (std::vector{ClearedLair, Lair}));
}


TEST_F(FLairTest, TakesOverLairsWithTheirIds)
{
    const std::unique_ptr<ILairs> Lairs = Create({Lair});
    FLair Free;
    Free.Id = FLairId(5000);
    Lairs->TakeOver({Free});
    EXPECT_EQ(Lairs->GetAll(), std::vector{Free});

    const std::optional<FLairId> Ruins = Lairs->AddRuins(CavePosition, {Guards(EUnitType::Hydra, 1)}, 10);
    ASSERT_TRUE(Ruins.has_value());
    EXPECT_GT(Ruins->GetValue(), 5000u);        // never one that was used before
}


TEST_F(FLairTest, KnowsWhoDeclined)
{
    Lair.Guards = {Guards(EUnitType::Sprites, 4), Guards(EUnitType::WarBears, 2)};
    Lair.Gold = 100;
    const FLair Before = Lair;
    Decisions.bEnters = false;

    EXPECT_EQ(Enter(), ELairResult::Declined);
    EXPECT_EQ(Log, (FCallLog{"ask", "event found"}));
    EXPECT_EQ(Decisions.LairQuestion->Lair, Cave);
    EXPECT_EQ(Decisions.LairQuestion->Type, ELairType::Cave);
    EXPECT_EQ(Decisions.LairQuestion->Position, CavePosition);
    EXPECT_EQ(Decisions.LairQuestion->Guard, EUnitType::Sprites);
    EXPECT_EQ(Found->Wizard, Merlin);
    EXPECT_EQ(Found->Lair, Cave);

    FLair Expected = Before;
    Expected.FoundBy = {Merlin};
    EXPECT_EQ(Lair, Expected);

    // Asked again, but not noted twice
    EXPECT_EQ(Enter(), ELairResult::Declined);
    EXPECT_EQ(Lair, Expected);
}


TEST_F(FLairTest, IsClearedWithoutABattleWhenEmpty)
{
    Lair.Gold = 70;
    Lair.Mana = 30;
    Decisions.bEnters = false;      // does not matter

    EXPECT_EQ(Enter(), ELairResult::Won);
    EXPECT_EQ(Log, (FCallLog{"ask", "event found", "event cleared", "gold 70", "mana 30"}));
    EXPECT_FALSE(Decisions.LairQuestion->Guard.has_value());
    EXPECT_FALSE(Lair.bIsIntact);
    EXPECT_EQ(Lair.FoundBy, std::vector{Merlin});
    EXPECT_TRUE(Lair.FoughtBy.empty());
}


// Only the first kind decides, as in the original.
TEST_F(FLairTest, IsEmptyWithoutAFirstKindOfGuards)
{
    Lair.Guards[1] = Guards(EUnitType::Sprites, 4);
    EXPECT_EQ(Enter(), ELairResult::Won);
    EXPECT_FALSE(HasCalled("fight"));
}


TEST_F(FLairTest, FightsBothKindsOfGuards)
{
    Lair.Guards = {FLairGuards{EUnitType::Sprites, 3, 5}, Guards(EUnitType::WarBears, 2)};
    EXPECT_EQ(Enter(), ELairResult::Won);
    EXPECT_EQ(Fight.Monsters, (std::vector<FMonsterGroup>{{EUnitType::Sprites, 3}, {EUnitType::WarBears, 2}}));
    EXPECT_EQ(Lair.FoughtBy, std::vector{Merlin});
    EXPECT_FALSE(Lair.bIsIntact);
    EXPECT_EQ(Lair.Guards[0], (FLairGuards{EUnitType::Sprites, 0, 5}));
    EXPECT_EQ(Lair.Guards[1], (FLairGuards{EUnitType::WarBears, 0, 2}));
}


TEST_F(FLairTest, KeepsSurvivorsOfBothKinds)
{
    Lair.Guards = {Guards(EUnitType::Sprites, 4), Guards(EUnitType::WarBears, 3)};
    Lair.Gold = 100;
    Fight.Result = {false, {EUnitType::WarBears, EUnitType::Sprites, EUnitType::WarBears}};

    EXPECT_EQ(Enter(), ELairResult::Lost);
    EXPECT_EQ(Log, (FCallLog{"ask", "event found", "fight"}));
    EXPECT_TRUE(Lair.bIsIntact);
    EXPECT_EQ(Lair.FoughtBy, std::vector{Merlin});
    EXPECT_EQ(Lair.Guards[0], (FLairGuards{EUnitType::Sprites, 1, 4}));
    EXPECT_EQ(Lair.Guards[1], (FLairGuards{EUnitType::WarBears, 2, 3}));
}


TEST_F(FLairTest, LosesNewKindsWhenThereWereTwo)
{
    Lair.Guards = {Guards(EUnitType::Ghouls, 4), Guards(EUnitType::Skeletons, 3)};
    Fight.Result = {false, {EUnitType::Zombies, EUnitType::Ghouls}};

    EXPECT_EQ(Enter(), ELairResult::Lost);
    EXPECT_EQ(Lair.Guards[0], (FLairGuards{EUnitType::Ghouls, 1, 4}));
    EXPECT_EQ(Lair.Guards[1], (FLairGuards{EUnitType::Skeletons, 0, 3}));
}


TEST_F(FLairTest, MakesTheFirstNewKindTheSecond)
{
    Lair.Guards = {Guards(EUnitType::Ghouls, 4), FLairGuards{EUnitType::Skeletons, 0, 2}};
    Fight.Result = {false, {EUnitType::Ghouls, EUnitType::Zombies, EUnitType::Sprites, EUnitType::Zombies}};

    EXPECT_EQ(Enter(), ELairResult::Lost);
    EXPECT_EQ(Fight.Monsters.size(), 1u);
    EXPECT_EQ(Lair.Guards[0], (FLairGuards{EUnitType::Ghouls, 1, 4}));
    // Only the first of them raises the initial count.
    EXPECT_EQ(Lair.Guards[1], (FLairGuards{EUnitType::Zombies, 2, 3}));
}


TEST_F(FLairTest, MovesTheSecondKindUpWhenTheFirstIsGone)
{
    Lair.Guards = {Guards(EUnitType::Ghouls, 4), Guards(EUnitType::Skeletons, 3)};
    Fight.Result = {false, {EUnitType::Skeletons, EUnitType::Skeletons}};

    EXPECT_EQ(Enter(), ELairResult::Lost);
    EXPECT_EQ(Lair.Guards[0], (FLairGuards{EUnitType::Skeletons, 2, 3}));
    EXPECT_EQ(Lair.Guards[1], (FLairGuards{EUnitType::Gargoyles, 0, 0}));
}


TEST_F(FLairTest, StaysEmptyWhenNobodySurvives)
{
    Lair.Guards[0] = Guards(EUnitType::Ghouls, 4);
    Fight.Result = {false, {}};

    EXPECT_EQ(Enter(), ELairResult::Lost);
    EXPECT_TRUE(Lair.bIsIntact);
    EXPECT_EQ(Lair.Guards[0], (FLairGuards{EUnitType::Ghouls, 0, 4}));
}


TEST_F(FLairTest, GivesEverythingInOrder)
{
    Lair.Gold = 200;
    Lair.Mana = 50;
    Lair.SpellRarity = 3;
    Lair.bHasPrisoner = true;
    Lair.ItemValues = {400, 700};

    const FLairReward Reward = EnterForReward();
    EXPECT_EQ(Log, (FCallLog{"ask", "event found", "item 400 0", "item 700 0", "roll spell 3", "pick prisoner", "event cleared", "gold 200", "mana 50",
        "ask prisoner", "prisoner 0", "event items 2", "learn " + std::to_string(ToIndex(ESpell::EarthLore))}));
    EXPECT_EQ(Reward, (FLairReward{200, 50, {FItemId(101), FItemId(102)}, ESpell::EarthLore, {}, EUnitType::HeroDwarf, 6}));
    EXPECT_EQ(Cleared->Wizard, Merlin);
    EXPECT_EQ(Cleared->Lair, Cave);
    EXPECT_EQ(Cleared->Type, ELairType::Cave);
    EXPECT_EQ(Cleared->Position, CavePosition);
    EXPECT_EQ(Units.PrisonerPosition, CavePosition);
    EXPECT_EQ(Decisions.PrisonerQuestion->Position, CavePosition);
}


TEST_F(FLairTest, GivesNoSpellWhenThereIsNoneToLearn)
{
    Lair.SpellRarity = 1;
    Spells.Reward.reset();
    EXPECT_EQ(EnterForReward(), FLairReward());
    EXPECT_EQ(Log.back(), "mana 0");
}


TEST_F(FLairTest, LetsAPrisonerGo)
{
    Lair.bHasPrisoner = true;
    Decisions.bAcceptsPrisoner = false;
    EXPECT_EQ(EnterForReward().Prisoner, EUnitType::HeroDwarf);
    EXPECT_FALSE(Units.PrisonerPosition.has_value());
}


TEST_F(FLairTest, HasNoPrisonerWithoutAFreeHeroSlot)
{
    Lair.bHasPrisoner = true;
    Units.bHasFreeHeroSlot = false;
    EXPECT_EQ(EnterForReward(), FLairReward());
    EXPECT_TRUE(HasCalled("pick prisoner"));        // which takes random numbers
    EXPECT_FALSE(HasCalled("ask prisoner"));
}


TEST_F(FLairTest, HasNoPrisonerOnAFullSquare)
{
    Lair.bHasPrisoner = true;
    Units.UnitsOnSquare = 9;
    EXPECT_EQ(EnterForReward(), FLairReward());
    EXPECT_FALSE(HasCalled("pick prisoner"));

    Lair = MakeCave();
    Lair.bHasPrisoner = true;
    Units.UnitsOnSquare = 8;
    EXPECT_EQ(EnterForReward().Prisoner, EUnitType::HeroDwarf);
}


TEST_F(FLairTest, HasNoPrisonerWhenThereIsNoHero)
{
    Lair.bHasPrisoner = true;
    Units.Prisoner.reset();
    EXPECT_EQ(EnterForReward(), FLairReward());
    EXPECT_FALSE(HasCalled("ask prisoner"));
}


TEST_F(FLairTest, GivesTwoBooks)
{
    PrepareSpecials(2, 0, {});
    Rolls.Rolls = {74, sbr_Chaos + 1, 1, sbr_Sorcery + 1};
    const FLairReward Reward = EnterForReward();
    EXPECT_EQ(Reward.Specials, (std::vector{Book(sbr_Chaos), Book(sbr_Sorcery)}));
    EXPECT_EQ(Reward.PartCount, 3);
}


TEST_F(FLairTest, RollsAgainForAForbiddenBook)
{
    PrepareSpecials(2, 0, {});
    Rolls.Rolls = {1, sbr_Life + 1, 1, sbr_Death + 1, 1, sbr_Life + 1};
    EXPECT_EQ(EnterForReward().Specials, (std::vector{Book(sbr_Life), Book(sbr_Life)}));
}


TEST_F(FLairTest, GivesTheBooksOfThePlace)
{
    const std::vector<std::pair<ELairType, int>> Places =
    {
        {ELairType::Tower, sbr_Nature}, {ELairType::ChaosNode, sbr_Chaos}, {ELairType::NatureNode, sbr_Nature}, {ELairType::SorceryNode, sbr_Sorcery},
        {ELairType::Dungeon, sbr_Death}, {ELairType::AncientTemple, sbr_Life}, {ELairType::Keep, sbr_Death}, {ELairType::Ruins, sbr_Death},
        {ELairType::FallenTemple, sbr_Life}
    };
    for(const auto & [Type, Realm] : Places)
    {
        Wizards.Wizard.Books = {};
        Lair = MakeCave();
        Lair.Type = Type;
        Lair.SpecialCount = 1;
        Rolls.Rolls = {1};
        EXPECT_EQ(EnterForReward().Specials, std::vector{Book(Realm)}) << ToIndex(Type);
    }

    Lair = MakeCave();
    Lair.Type = ELairType::MonsterLair;
    Lair.SpecialCount = 1;
    Rolls.Rolls = {1, sbr_Sorcery + 1};
    EXPECT_EQ(EnterForReward().Specials, std::vector{Book(sbr_Sorcery)});
}


TEST_F(FLairTest, GivesTwoSmallPerks)
{
    PrepareSpecials(2, 0, {EMagePerk::Alchemy});
    // One that the wizard has, and Myrran, are rolled again.
    Rolls.Rolls = {75, RollOf(EMagePerk::Alchemy), RollOf(EMagePerk::Myrran), RollOf(EMagePerk::Conjurer), 100, RollOf(EMagePerk::Artificer)};
    const FLairReward Reward = EnterForReward();
    EXPECT_EQ(Reward.Specials, (std::vector{Perk(EMagePerk::Conjurer), Perk(EMagePerk::Artificer)}));
    EXPECT_EQ(Reward.PartCount, 3);
}


TEST_F(FLairTest, GivesOneBigPerkForTwoPoints)
{
    for(const EMagePerk Type : {EMagePerk::Warlord, EMagePerk::Channeler, EMagePerk::DivinePower, EMagePerk::Famous, EMagePerk::InfernalPower})
    {
        Lair = MakeCave();
        PrepareSpecials(2, 0, {});
        Wizards.Wizard.Perks = {};
        Wizards.Wizard.Books[sbr_Life] = 1;     // does not keep Infernal Power away, as in the original
        Rolls.Rolls = {75, RollOf(Type)};
        EXPECT_EQ(EnterForReward().Specials, std::vector{Perk(Type)});
    }
}


TEST_F(FLairTest, GivesNoBigPerkForOnePoint)
{
    PrepareSpecials(1, 0, {});
    Rolls.Rolls = {75, RollOf(EMagePerk::Warlord), RollOf(EMagePerk::Conjurer)};
    EXPECT_EQ(EnterForReward().Specials, std::vector{Perk(EMagePerk::Conjurer)});

    Lair = MakeCave();
    PrepareSpecials(2, 0, {});
    Rolls.Rolls = {1, sbr_Nature + 1, 75, RollOf(EMagePerk::Famous), RollOf(EMagePerk::Artificer)};
    EXPECT_EQ(EnterForReward().Specials, (std::vector{Book(sbr_Nature), Perk(EMagePerk::Artificer)}));
}


TEST_F(FLairTest, StartsOverAfterAHundredUselessPerks)
{
    PrepareSpecials(1, 0, {});
    Rolls.Rolls.assign(101, RollOf(EMagePerk::Myrran));
    Rolls.Rolls.front() = 75;
    Rolls.Rolls.push_back(1);
    Rolls.Rolls.push_back(sbr_Chaos + 1);
    EXPECT_EQ(EnterForReward().Specials, std::vector{Book(sbr_Chaos)});
}


const std::vector<EMagePerk> SixPerks = {EMagePerk::Alchemy, EMagePerk::Archmage, EMagePerk::Runemaster, EMagePerk::Conjurer, EMagePerk::Charismatic, EMagePerk::Artificer};

TEST_F(FLairTest, GivesOnlyPerksAfterTwelveBooks)
{
    PrepareSpecials(1, 12, {});
    Rolls.Rolls = {1, sbr_Nature + 1};
    EXPECT_EQ(EnterForReward().Specials, std::vector{Book(sbr_Nature)});

    Lair = MakeCave();
    PrepareSpecials(1, 13, {});
    Rolls.Rolls = {1, RollOf(EMagePerk::Conjurer)};
    EXPECT_EQ(EnterForReward().Specials, std::vector{Perk(EMagePerk::Conjurer)});
}


TEST_F(FLairTest, GivesOnlyBooksAfterFivePerks)
{
    PrepareSpecials(1, 0, SixPerks);
    Wizards.Wizard.Perks.reset(static_cast<size_t>(ToIndex(EMagePerk::Artificer)));
    Rolls.Rolls = {100, RollOf(EMagePerk::Artificer)};
    EXPECT_EQ(EnterForReward().Specials, std::vector{Perk(EMagePerk::Artificer)});

    Lair = MakeCave();
    Lair.SpecialCount = 1;
    Rolls.Rolls = {100, sbr_Nature + 1};
    EXPECT_EQ(EnterForReward().Specials, std::vector{Book(sbr_Nature)});
}


TEST_F(FLairTest, GivesAnItemWhenTheWizardHasEverything)
{
    PrepareSpecials(2, 13, SixPerks);
    Lair.ItemValues = {500};
    Rolls.Rolls = {50};
    const FLairReward Reward = EnterForReward();
    EXPECT_EQ(Log, (FCallLog{"ask", "event found", "item 500 0", "item 0 1200", "event cleared", "gold 0", "mana 0", "event items 2"}));
    EXPECT_EQ(Reward, (FLairReward{0, 0, {FItemId(101), FItemId(102)}, std::nullopt, {}, std::nullopt, 3}));
    EXPECT_EQ(Lair.ItemValues.size(), 2u);
}


TEST_F(FLairTest, GivesManaWhenThereIsNoRoomForAnItem)
{
    PrepareSpecials(2, 13, SixPerks);
    Lair.ItemValues = {500, 500, 500};
    Rolls.Rolls = {50};
    FLairReward Reward = EnterForReward();
    EXPECT_EQ(Reward.Mana, 1000);
    EXPECT_EQ(Reward.Items.size(), 3u);
    EXPECT_EQ(Reward.PartCount, 4);         // the mana is not counted, as in the original
    EXPECT_TRUE(HasCalled("mana 1000"));

    Lair = MakeCave();
    Lair.SpecialCount = 2;
    Lair.ItemValues = {500, 500, 500};
    Lair.Mana = 20;
    Rolls.Rolls = {50};
    Reward = EnterForReward();
    EXPECT_EQ(Reward.Mana, 1020);
    EXPECT_EQ(Reward.PartCount, 5);
}


TEST_F(FLairTest, GivesAnItemWhenOnlyAForbiddenBookIsLeft)
{
    PrepareSpecials(2, 0, SixPerks);
    Lair.Type = ELairType::Dungeon;
    Wizards.Wizard.Books[sbr_Life] = 1;
    Rolls.Rolls = {1};
    const FLairReward Reward = EnterForReward();
    EXPECT_TRUE(Reward.Specials.empty());
    EXPECT_EQ(Reward.Items.size(), 1u);
}


TEST_F(FLairTest, ClearsATowerOnBothPlanes)
{
    FLair Tower = MakeCave();
    Tower.Id = FLairId(1);
    Tower.Type = ELairType::Tower;
    FLair OtherSide = Tower;
    OtherSide.Id = FLairId(2);
    OtherSide.Position.Plane = EPlane::Arcanus;
    FLair OtherTower = Tower;
    OtherTower.Id = FLairId(3);
    OtherTower.Position.Square = FMapSquare{20, 16};

    for(const FLairId Entered : {Tower.Id, OtherSide.Id})
    {
        const std::unique_ptr<ILairs> Lairs = Create({OtherTower, Tower, OtherSide});
        EXPECT_EQ(Lairs->Enter(Entered, Merlin, Decisions), ELairResult::Won);
        EXPECT_FALSE(Lairs->FindAt(Tower.Position).has_value());
        EXPECT_FALSE(Lairs->FindAt(OtherSide.Position).has_value());
        EXPECT_TRUE(Lairs->FindAt(OtherTower.Position).has_value());
    }
}


TEST_F(FLairTest, OnlyTowersHaveAnotherSide)
{
    FLair OtherCave = MakeCave();
    OtherCave.Id = FLairId(1);
    OtherCave.Position.Plane = EPlane::Arcanus;
    const std::unique_ptr<ILairs> Lairs = Create({OtherCave, Lair});
    EXPECT_EQ(Lairs->Enter(Cave, Merlin, Decisions), ELairResult::Won);
    EXPECT_TRUE(Lairs->FindAt(OtherCave.Position).has_value());
}


// Original bug: guards that are found only by the last of 200 rolls are not used.
TEST_F(FLairTest, HasNoGuardsAfterTwoHundredRolls)
{
    // The first rolls are given, the rest is random.
    class FPreparedRandom final : public IRandom
    {
    public:
        explicit FPreparedRandom(std::deque<int> InRolls) : Rolls(std::move(InRolls)) {}

        int Roll(int Sides) override
        {
            if(Rolls.empty())
            {
                return Generator.Roll(Sides);
            }
            const int Result = Rolls.front();
            Rolls.pop_front();
            return Result;
        }

    private:
        std::deque<int> Rolls;
        FRandom Generator;
    };

    // A tower with a budget of 700, guarded by Chaos. The one unit there is costs more than half of that, so only a roll of 1 finds it.
    UnitTypes.resize(static_cast<size_t>(ToIndex(EUnitType::Count)));
    UnitTypes[static_cast<size_t>(ToIndex(EUnitType::Hydra))] = FUnitTypeInfo{ERace::Chaos, 400, 0};
    FLairSites Sites;
    Sites.Towers = {FMapSquare{5, 5}};
    Sites.IsOcean = [](FMapPosition) { return false; };

    for(const int UselessRolls : {198, 199})
    {
        std::deque<int> TowerRolls = {1, 3};
        TowerRolls.insert(TowerRolls.end(), static_cast<size_t>(UselessRolls), 2);
        TowerRolls.push_back(1);
        FPreparedRandom Prepared(TowerRolls);
        const std::unique_ptr<ILairs> Lairs = CreateLairs(UnitTypes, Wizards, Units, Items, Spells, Battles, Prepared, Ids, Events);
        Lairs->Generate(Sites, FGameSettings{god_Hard, 1, 1});

        const FLairGuards Expected = (UselessRolls == 198) ? Guards(EUnitType::Hydra, 1) : FLairGuards();
        EXPECT_EQ(Lairs->GetAll().front().Guards[0], Expected) << UselessRolls;
    }
}


TEST_F(FLairTest, GeneratesAWorld)
{
    // Three kinds of guards per realm
    UnitTypes.resize(static_cast<size_t>(ToIndex(EUnitType::Count)));
    for(size_t Index = static_cast<size_t>(ToIndex(EUnitType::HellHounds)); Index < UnitTypes.size(); Index++)
    {
        const int Number = static_cast<int>(Index);
        UnitTypes[Index] = FUnitTypeInfo{static_cast<ERace>(ToIndex(ERace::Nature) + (Number % 5)), 20 + (100 * ((Number / 5) % 3)), 0};
    }
    FLairSites Sites;
    for(int16_t Number = 0; Number < 6; Number++)
    {
        Sites.Towers.push_back(FMapSquare{static_cast<int16_t>(5 + (9 * Number)), 20});
    }
    Sites.Nodes.push_back({FMapPosition{{0, 0}, EPlane::Myrror}, ENodeType::Chaos, 15});
    Sites.IsOcean = [](FMapPosition Position) { return Position.Square.X < 20; };

    FRandom Generator(12345);
    const std::unique_ptr<ILairs> Lairs = CreateLairs(UnitTypes, Wizards, Units, Items, Spells, Battles, Generator, Ids, Events, {Lair});
    Lairs->Generate(Sites, FGameSettings{3, 1, 1});

    const std::vector<FLair> All = Lairs->GetAll();
    ASSERT_EQ(All.size(), 12u + 1u + 25u + 32u + 3u);
    for(size_t Index = 0; Index < All.size(); Index++)
    {
        EXPECT_EQ(All[Index].Id, FLairId(static_cast<uint32_t>(Index + 1)));
        EXPECT_EQ(All[Index].bIsIntact, Index < (All.size() - 3));
        EXPECT_LE(All[Index].Guards[0].Count + All[Index].Guards[1].Count, 9);
    }
    for(size_t Index = 0; Index < 6; Index++)
    {
        FLair OtherSide = All[Index];
        EXPECT_EQ(OtherSide.Type, ELairType::Tower);
        EXPECT_EQ(OtherSide.Position, (FMapPosition{Sites.Towers[Index], EPlane::Arcanus}));
        OtherSide.Id = All[Index + 6].Id;
        OtherSide.Position.Plane = EPlane::Myrror;
        EXPECT_EQ(All[Index + 6], OtherSide);
    }
    EXPECT_EQ(All[12].Type, ELairType::ChaosNode);
    EXPECT_EQ(All[12].Position, Sites.Nodes[0].Position);
    for(size_t Index = 13; Index < (All.size() - 3); Index++)
    {
        EXPECT_GE(All[Index].Type, ELairType::Cave);
        EXPECT_GE(All[Index].Position.Square.X, 20);
    }
}


TEST_F(FLairTest, PutsRuinsInTheFirstFreeEntry)
{
    FLair Old = MakeFree(11);
    Old.Type = ELairType::Keep;
    Old.Mana = 50;
    Old.ItemValues = {300};
    Old.FoundBy = {Merlin};
    const std::unique_ptr<ILairs> Lairs = Create({Lair, Old, MakeFree(12)});
    ASSERT_TRUE(Lairs->HasRoomForRuins());

    const FMapPosition Position{{30, 5}, EPlane::Arcanus};
    const std::optional<FLairId> Ruins = Lairs->AddRuins(Position, {FLairGuards{EUnitType::Hydra, 2, 0}, FLairGuards{EUnitType::HellHounds, 5, 0}}, 120);
    ASSERT_TRUE(Ruins.has_value());

    FLair Expected;
    Expected.Id = *Ruins;
    Expected.Type = ELairType::Ruins;
    Expected.Position = Position;
    Expected.bIsIntact = true;
    Expected.Guards = {Guards(EUnitType::Hydra, 2), Guards(EUnitType::HellHounds, 5)};
    Expected.Gold = 120;
    EXPECT_EQ(Lairs->GetAll(), (std::vector{Lair, Expected, MakeFree(12)}));
    EXPECT_EQ(Lairs->FindAt(Position), Ruins);
    EXPECT_FALSE(Lairs->Find(Old.Id).has_value());

    // The next town gets the last entry, then there is no room any more.
    EXPECT_TRUE(Lairs->AddRuins(FMapPosition{{31, 9}, EPlane::Arcanus}, {}, 0).has_value());
    EXPECT_FALSE(Lairs->HasRoomForRuins());
    EXPECT_FALSE(Lairs->AddRuins(FMapPosition{{35, 9}, EPlane::Arcanus}, {}, 0).has_value());
    EXPECT_EQ(Lairs->GetAll().size(), 3u);
}


TEST_F(FLairTest, HasRoomForRuinsAfterALairIsCleared)
{
    const std::unique_ptr<ILairs> Lairs = Create({Lair});
    EXPECT_FALSE(Lairs->HasRoomForRuins());
    EXPECT_EQ(Lairs->Enter(Cave, Merlin, Decisions), ELairResult::Won);
    EXPECT_TRUE(Lairs->HasRoomForRuins());
}


TEST_F(FLairTest, SavesAndLoads)
{
    Lair.Guards = {FLairGuards{EUnitType::Zombies, 9, 4}, FLairGuards{EUnitType::Sprites, 1, 2}};     // more than at the start: they raised others
    Lair.Gold = 300;
    Lair.Mana = 10;
    Lair.SpellRarity = 4;
    Lair.bHasPrisoner = true;
    Lair.ItemValues = {300, 400, 500};
    Lair.FoundBy = {Merlin, FWizardId(1)};
    Lair.FoughtBy = {Merlin};
    FLair Temple = MakeCave();
    Temple.Id = FLairId(11);
    Temple.Type = ELairType::AncientTemple;
    Temple.SpecialCount = 2;
    const std::vector<FLair> All = {Lair, Temple, MakeFree(12)};

    FArchive Saved;
    Create(All)->Serialize(Saved);
    ASSERT_FALSE(Saved.HasError());

    FArchive Loaded(Saved.GetData());
    const std::unique_ptr<ILairs> Lairs = Create({MakeCave()});
    Lairs->Serialize(Loaded);
    EXPECT_FALSE(Loaded.HasError());
    EXPECT_EQ(Lairs->GetAll(), All);
}


TEST_F(FLairTest, RefusesDamagedData)
{
    Lair.ItemValues = {300, 400};
    FArchive Saved;
    Create({Lair, MakeFree(12)})->Serialize(Saved);
    const std::vector<uint8_t> Good = Saved.GetData();
    for(size_t Size = 0; Size < Good.size(); Size++)
    {
        FArchive Loaded(std::vector<uint8_t>(Good.begin(), Good.begin() + static_cast<std::ptrdiff_t>(Size)));
        Create({})->Serialize(Loaded);
        EXPECT_TRUE(Loaded.HasError()) << Size;
    }
}


// The checksum is right, but the lair makes no sense.
TEST_F(FLairTest, RefusesImpossibleLairs)
{
    const std::vector<void (*)(FLair &)> Mistakes =
    {
        [](FLair & Wrong) { Wrong.Id = FLairId(); },
        [](FLair & Wrong) { Wrong.Type = ELairType::None; },
        [](FLair & Wrong) { Wrong.Type = ELairType::Count; },
        [](FLair & Wrong) { Wrong.Position.Square.X = 60; },
        [](FLair & Wrong) { Wrong.Position.Plane = EPlane::Count; },
        [](FLair & Wrong) { Wrong.Guards[1].Type = EUnitType::Count; },
        [](FLair & Wrong) { Wrong.Guards[0].Count = -1; },
        [](FLair & Wrong) { Wrong.Guards[1].InitialCount = -1; },
        [](FLair & Wrong) { Wrong.SpellRarity = 5; },
        [](FLair & Wrong) { Wrong.SpellRarity = -1; },
        [](FLair & Wrong) { Wrong.SpecialCount = 3; },
        [](FLair & Wrong) { Wrong.SpecialCount = -1; },
        [](FLair & Wrong) { Wrong.ItemValues = {300, 300, 300, 300}; }
    };
    for(size_t Index = 0; Index < Mistakes.size(); Index++)
    {
        FLair Wrong = MakeCave();
        Mistakes[Index](Wrong);
        FArchive Saved;
        Create({Wrong})->Serialize(Saved);

        FArchive Loaded(Saved.GetData());
        Create({})->Serialize(Loaded);
        EXPECT_TRUE(Loaded.HasError()) << Index;
    }
}
