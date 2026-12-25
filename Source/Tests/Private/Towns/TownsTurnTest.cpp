// The parts of a turn

#include <array>
#include <cstddef>
#include <vector>

#include <gtest/gtest.h>

#include "Towns/TownsFixture.h"

namespace
{

using EKind = FTownReport::EKind;


class FTownsTurnTest : public FTownsTest
{
protected:
    void Grow()
    {
        Reports.clear();
        Towns->Grow(Input, {.AfterTown = [this](FCityId Town) { Visited.push_back(Town); }, .HasNoRoom = {},
            .ChooseProduct = [this](FCityId Town) { Choosing.push_back(Town); }, .TownIsGone = [this](const FTown & Town) { Gone.push_back(Town); }});
    }

    // Finishes in the next turn
    FCityId AddWithProduct(const FProduct & Product, int Population = 5, FMapPosition Position = Home, FWizardId Owner = FWizardId(1))
    {
        return Add(Population, Position, [=](FTown & Edited)
        {
            Edited.Product = Product;
            Edited.Production = 90;
            Edited.Output.Production = 10;
            Edited.Owner = Owner;
        });
    }

    std::vector<FCityId> Visited;
    std::vector<FCityId> Choosing;
    std::vector<FTown> Gone;
};

} // namespace


TEST_F(FTownsTurnTest, OutpostsGrowAndShrinkAtRandom)
{
    Tables.Races[0].OutpostGrowth = 10;
    const FCityId Outpost = Add(0);
    Add(3, FarAway);
    Random.Rolls = {31, 6, 31, 5, 2, 32, 6, 1, 1, 3, 1};
    Towns->GrowOutposts(Input);         // 21 + 10 percent, and 5 for a loss
    EXPECT_EQ(Random.AskedSides, (std::vector{100, 3, 100}));
    EXPECT_EQ(Get(Outpost).Growth, 3 + 6);
}


TEST_F(FTownsTurnTest, WhatOutpostsLike)
{
    const auto GetPercents = [this](const FEdit & Change)
    {
        // The smallest roll that is too high shows the chance.
        std::array<int, 2> Percents = {};
        for(size_t Which = 0; Which < Percents.size(); Which++)
        {
            for(int Roll = 1; Roll <= 100; Roll++)
            {
                Towns = Make();
                const FCityId Outpost = Add(0, Home, Change);
                Random.AskedSides.clear();
                Random.Rolls = (Which == 0) ? std::vector{Roll, 100, 100} : std::vector{100, Roll, 1};
                Towns->GrowOutposts(Input);
                const int Growth = Get(Outpost).Growth;
                Percents[Which] += ((Which == 0) ? (Growth > 3) : (Growth < 3)) ? 1 : 0;
            }
        }
        return Percents;
    };
    const auto With = [this](ECityEnchantment Enchantment)
    {
        return [=, this](FTown & Edited) { Edited.Enchantments[static_cast<size_t>(ToIndex(Enchantment))] = Raven; };
    };
    using FPercents = std::array<int, 2>;
    Map.Everywhere.FoodHalves = 2;
    EXPECT_EQ(GetPercents({}), (FPercents{10, 5}));
    EXPECT_EQ(GetPercents(With(ECityEnchantment::GaiasBlessing)), (FPercents{35, 5}));
    EXPECT_EQ(GetPercents(With(ECityEnchantment::StreamOfLife)), (FPercents{20, 5}));
    EXPECT_EQ(GetPercents(With(ECityEnchantment::EvilPresence)), (FPercents{10, 10}));
    EXPECT_EQ(GetPercents(With(ECityEnchantment::Pestilence)), (FPercents{10, 15}));
    EXPECT_EQ(GetPercents(With(ECityEnchantment::Famine)), (FPercents{10, 15}));
    EXPECT_EQ(GetPercents(With(ECityEnchantment::ChaosRift)), (FPercents{10, 15}));
    const std::vector<int> ByDifficulty = {10, 10, 15, 20, 40};
    for(int Difficulty = 0; Difficulty < 5; Difficulty++)
    {
        Settings.Difficulty = Difficulty;
        EXPECT_EQ(GetPercents({})[0], ByDifficulty[static_cast<size_t>(Difficulty)]);
    }
}


// Not at the one of the loop: the first town takes its first square 21 times, the second one its second.
TEST_F(FTownsTurnTest, OutpostsLookAtOneSquareOnly)
{
    constexpr FMapPosition FirstSquare = {{9, 18}, EPlane::Arcanus};
    constexpr FMapPosition SecondSquare = {{10, 18}, EPlane::Arcanus};
    Map.Everywhere.FoodHalves = 0;
    PutAt(SecondSquare, [](FTownSquare & Square) { Square.Mineral = 1; });
    const FCityId First = Add(0);
    Random.Rolls = {1, 100, 100, 3, 100, 1, 100};
    Towns->GrowOutposts(Input);
    EXPECT_EQ(Get(First).Growth, 3);
    PutAt(FirstSquare, [](FTownSquare & Square) { Square.Mineral = 1; });
    Towns->GrowOutposts(Input);
    EXPECT_EQ(Get(First).Growth, 6);

    // Corruption leaves a single square to this one, so it takes the second one of the outpost before.
    Map.Everywhere.bIsCorrupted = true;
    PutAt(FirstSquare, [](FTownSquare & Square) { Square = {.bIsCorrupted = false}; });
    PutAt(SecondSquare, [](FTownSquare & Square) { Square = {.Mineral = 5}; });
    PutAt(FarAway, [](FTownSquare & Square) { Square = {.bIsCorrupted = false}; });
    const FCityId Second = Add(0, FarAway);
    Random.AskedSides.clear();
    Random.Rolls = {1, 100, 10, 2, 100};
    Towns->GrowOutposts(Input);
    EXPECT_EQ(Get(First).Growth, 6);
    EXPECT_EQ(Get(Second).Growth, 5);
}


TEST_F(FTownsTurnTest, FromThe26thTownOnOutpostsLookAtEverySquare)
{
    Map.Everywhere.FoodHalves = 0;
    PutAt({{9, 18}, EPlane::Arcanus}, [](FTownSquare & Square) { Square.Mineral = 3; });
    for(int Index = 0; Index < 25; Index++)
    {
        Add(1, FarAway);
    }
    const FCityId Outpost = Add(0);
    Random.Rolls = {5, 1, 100, 6, 100};
    Towns->GrowOutposts(Input);
    EXPECT_EQ(Get(Outpost).Growth, 4);
    Towns->GrowOutposts(Input);
    EXPECT_EQ(Get(Outpost).Growth, 4);
}


TEST_F(FTownsTurnTest, AnOutpostBecomesATown)
{
    const FCityId Outpost = Add(0, Home, [](FTown & Edited) { Edited.Growth = 11; });
    const FCityId Other = Add(0, FarAway, [](FTown & Edited) { Edited.Growth = 9; });
    Grow();
    EXPECT_EQ(Get(Outpost).Population, 1);
    EXPECT_EQ(Get(Outpost).Size, 1);
    EXPECT_EQ(Get(Outpost).Farmers, 1);
    EXPECT_EQ(Get(Outpost).Growth, 11);
    EXPECT_EQ(Get(Outpost).Output.Food, 2);
    EXPECT_TRUE(Get(Other).IsOutpost());
    EXPECT_EQ(GetReportKinds(), std::vector{EKind::BecameTown});
    EXPECT_EQ(Visited, (std::vector{Outpost, Other}));
}


TEST_F(FTownsTurnTest, AfterADesertedOutpostTheNextTownStartsAgain)
{
    const FCityId Outpost = Add(0, FarAway, [](FTown & Edited) { Edited.Growth = 0; });
    const FCityId Victim = Add(12, Home, [](FTown & Edited) { Edited.Growth = 50; });
    const FCityId Last = Add(5, OnMyrror);
    Grow();
    EXPECT_EQ(Towns->Find(Outpost), nullptr);
    EXPECT_EQ(Get(Victim).Population, 1);
    EXPECT_EQ(GetReportKinds(), (std::vector{EKind::Deserted, EKind::BecameTown}));
    EXPECT_EQ(Reports[0].Town, Outpost);
    EXPECT_EQ(Reports[1].Town, Victim);
    EXPECT_EQ(Visited, (std::vector{Victim, Last}));
    EXPECT_GT(Get(Last).Growth, 3);
}


TEST_F(FTownsTurnTest, NothingComesAfterTheLastOutpost)
{
    Add(0, FarAway, [](FTown & Edited) { Edited.Growth = -1; });
    Grow();
    EXPECT_TRUE(Towns->GetAll().empty());
    EXPECT_TRUE(Visited.empty());
}


TEST_F(FTownsTurnTest, ATownGrows)
{
    const FCityId Town = Add(10, Home, [](FTown & Edited) { Edited.Growth = 60; Edited.Farmers = 7; });
    Grow();
    EXPECT_EQ(Get(Town).Growth, 66);
    EXPECT_TRUE(Reports.empty());
    Edit(Town, [](FTown & Edited) { Edited.Growth = 97; });
    Grow();
    EXPECT_EQ(Get(Town).Population, 11);
    EXPECT_EQ(Get(Town).Growth, 0);
    EXPECT_EQ(Get(Town).Farmers, 8);        // still two more than needed
    EXPECT_EQ(Get(Town).Size, 3);
    EXPECT_EQ(GetReportKinds(), std::vector{EKind::Grew});
}


TEST_F(FTownsTurnTest, LimitsOfGrowth)
{
    Map.Everywhere.FoodHalves = 8;
    const auto MakeFull = [](FTown & Edited) { Edited.Growth = 99; };
    const FCityId Large = Add(24, Home, MakeFull);
    const FCityId Free = Add(8, FarAway, MakeFull);
    Edit(Free, [](FTown & Edited) { Edited.Owner = FWizardId(); });
    Settings.Difficulty = 4;
    Grow();
    EXPECT_EQ(Get(Large).Population, 25);
    EXPECT_EQ(Get(Large).Size, 5);
    EXPECT_EQ(Get(Free).Population, 8);
    EXPECT_EQ(Get(Free).Growth, 0);
    EXPECT_EQ(Get(Free).Size, 3);
    Edit(Large, [](FTown & Edited) { Edited.Growth = 120; Edited.Output.Food = 25; });
    Grow();
    EXPECT_EQ(Get(Large).Population, 25);
    EXPECT_EQ(Get(Large).Growth, 120);
}


TEST_F(FTownsTurnTest, HungryTownsShrink)
{
    const auto Starve = [](FTown & Edited) { Edited.Output.Food = 0; Edited.Growth = 2; };
    const FCityId Large = Add(24, Home, Starve);
    const FCityId Small = Add(1, FarAway, Starve);
    Grow();
    EXPECT_EQ(Get(Large).Population, 23);
    EXPECT_EQ(Get(Large).Growth, 2 - 120 + 100);
    EXPECT_EQ(Get(Large).Size, 6);          // as in the original
    EXPECT_EQ(Get(Large).Farmers, 12);
    EXPECT_EQ(Get(Small).Population, 1);
    EXPECT_EQ(Get(Small).Growth, 5);
    EXPECT_EQ(GetReportKinds(), std::vector{EKind::Shrank});
}


TEST_F(FTownsTurnTest, HousingCorrectsTheFarmers)
{
    Wizards->SetTaxRate(Merlin, 4);
    const FCityId Town = Add(10, Home, [](FTown & Edited) { Edited.Farmers = 8; Edited.Product = Housing; });
    Grow();
    EXPECT_EQ(Get(Town).Farmers, 10);
}


TEST_F(FTownsTurnTest, PestilenceKillsLargeTownsFaster)
{
    const FCityId Town = Add(5);
    Towns->SetEnchantment(Town, ECityEnchantment::Pestilence, Raven);
    Random.Rolls = {5, 4};
    Grow();
    EXPECT_EQ(Get(Town).Population, 5);
    EXPECT_EQ(Random.AskedSides, std::vector{10});
    Grow();
    EXPECT_EQ(Get(Town).Population, 4);
    EXPECT_EQ(Get(Town).Size, 2);
    EXPECT_EQ(GetReportKinds(), std::vector{EKind::Shrank});
}


TEST_F(FTownsTurnTest, ABuildingIsFinished)
{
    const FProduct Temple = FProduct::Make(EBuilding::Temple);
    const FProduct Parthenon = FProduct::Make(EBuilding::Parthenon);
    const FCityId Town = AddWithProduct(Temple);
    Edit(Town, [=](FTown & Edited) { Edited.Queue = {Temple, Parthenon, TradeGoods}; Edited.Output.Production = 9; });
    SetState(Town, EBuilding::Shrine);
    Grow();
    EXPECT_EQ(Get(Town).Production, 99);
    EXPECT_TRUE(Reports.empty());
    Grow();
    EXPECT_EQ(GetState(Town, EBuilding::Temple), EBuildingState::Built);
    EXPECT_EQ(GetState(Town, EBuilding::Shrine), EBuildingState::Replaced);
    EXPECT_EQ(Get(Town).BuildingCount, 1);
    EXPECT_EQ(Get(Town).Production, 0);
    EXPECT_EQ(Get(Town).Product, Parthenon);
    EXPECT_EQ(Get(Town).Queue, (std::vector{Parthenon, TradeGoods}));
    ASSERT_EQ(GetReportKinds(), std::vector{EKind::ProductFinished});
    EXPECT_EQ(Reports[0].Product, Temple);
}


TEST_F(FTownsTurnTest, ABuildingThatIsNotJustMissing)
{
    const auto Expect = [this](EBuildingState Before, EBuildingState Expected)
    {
        Towns = Make();
        const FCityId Town = AddWithProduct(FProduct::Make(EBuilding::Smithy));
        SetState(Town, EBuilding::Smithy, Before);
        Grow();
        EXPECT_EQ(GetState(Town, EBuilding::Smithy), Expected);
    };
    Expect(EBuildingState::NotBuilt, EBuildingState::Built);
    Expect(EBuildingState::Replaced, EBuildingState::Built);
    Expect(EBuildingState::Built, EBuildingState::Removed);
    Expect(EBuildingState::Removed, EBuildingState::Removed);
}


TEST_F(FTownsTurnTest, IndependentTownsBuildSlowly)
{
    const FCityId Free = AddWithProduct(FProduct::Make(EBuilding::Smithy), 5, Home, FWizardId());
    const FCityId Trainer = AddWithProduct(FProduct::Make(Ship), 5, FarAway, FWizardId());
    Edit(Trainer, [](FTown & Edited) { Edited.Production = 0; });
    Grow();
    EXPECT_EQ(Get(Free).Production, 95);
    EXPECT_EQ(Get(Trainer).Production, 10);
}


TEST_F(FTownsTurnTest, WithoutAQueue)
{
    const FCityId Builder = AddWithProduct(FProduct::Make(EBuilding::Smithy));
    const FCityId Trainer = AddWithProduct(FProduct::Make(Ship), 5, FarAway);
    const FCityId Trader = AddWithProduct(TradeGoods, 5, OnMyrror);
    Grow();
    EXPECT_EQ(Get(Builder).Product, Housing);
    EXPECT_EQ(Get(Builder).Queue, std::vector{Housing});
    EXPECT_EQ(Get(Trainer).Product, FProduct::Make(Ship));
    EXPECT_EQ(Get(Trainer).Queue, (std::vector{FProduct::Make(Ship), Repeat}));
    EXPECT_EQ(Get(Trader).Product, TradeGoods);
    EXPECT_EQ(Get(Trader).Production, 90);
    EXPECT_EQ(Units.Asked.size(), 1U);
    Edit(Trainer, [](FTown & Edited) { Edited.Production = 90; });
    Grow();
    EXPECT_EQ(Get(Trainer).Product, FProduct::Make(Ship));
    EXPECT_EQ(Units.Asked.size(), 2U);
}


TEST_F(FTownsTurnTest, NothingToRepeatAnyMore)
{
    const FCityId Town = AddWithProduct(FProduct::Make(EBuilding::Smithy));
    Edit(Town, [](FTown & Edited) { Edited.Queue = {Edited.Product, FProduct::Make(Soldier), Repeat}; });
    Grow();     // no Barracks
    EXPECT_EQ(Get(Town).Product, TradeGoods);
}


TEST_F(FTownsTurnTest, ComputerPlayersAreAskedForEveryProduct)
{
    Towns->SetLeader(Raven, ETownLeader::Computer);
    const FCityId Builder = AddWithProduct(FProduct::Make(EBuilding::Smithy), 5, Home, Raven);
    const FCityId Trainer = AddWithProduct(FProduct::Make(Ship), 5, FarAway, Raven);
    const FCityId Trader = AddWithProduct(TradeGoods, 5, OnMyrror, Raven);
    const FCityId Busy = AddWithProduct(FProduct::Make(EBuilding::Smithy), 5, {{25, 25}, EPlane::Arcanus}, Raven);
    Edit(Busy, [](FTown & Edited) { Edited.Production = 0; });
    Grow();
    EXPECT_EQ(Towns->GetUndecided(Raven), (std::vector{Builder, Trainer, Trader}));
    EXPECT_TRUE(Towns->GetUndecided(FWizardId()).empty());
    Add(0, {{50, 25}, EPlane::Arcanus}, [this](FTown & Edited) { Edited.Owner = Raven; Edited.Product = Undecided; });
    EXPECT_EQ(Towns->GetUndecided(Raven).size(), 3U);       // an outpost can not work on anything
    Towns->SetLeader(Raven, ETownLeader::Person);
    Edit(Builder, [](FTown & Edited) { Edited.Product = TradeGoods; });
    Grow();
    EXPECT_EQ(Towns->GetUndecided(Raven), (std::vector{Trainer, Trader}));
}


TEST_F(FTownsTurnTest, TheGrandVizierOnlyChoosesWhenTheQueueIsAtItsEnd)
{
    Towns->SetLeader(Merlin, ETownLeader::PersonWithVizier);
    const FProduct Smithy = FProduct::Make(EBuilding::Smithy);
    const FProduct Bank = FProduct::Make(EBuilding::Bank);
    const FCityId Town = AddWithProduct(Smithy);
    Edit(Town, [=](FTown & Edited) { Edited.Queue = {Smithy, Bank, TradeGoods}; });
    const FCityId Trader = AddWithProduct(TradeGoods, 5, FarAway);
    Edit(Trader, [=](FTown & Edited) { Edited.Queue = {TradeGoods}; });
    Grow();
    EXPECT_EQ(Get(Town).Product, Bank);
    EXPECT_EQ(Get(Trader).Product, TradeGoods);
    Edit(Town, [](FTown & Edited) { Edited.Production = 90; });
    Grow();
    EXPECT_EQ(Get(Town).Product, Undecided);
    EXPECT_TRUE(Get(Town).Queue.empty());
    Edit(Town, [=](FTown & Edited) { Edited.Product = Bank; });     // the vizier has chosen
    Grow();
    EXPECT_EQ(Get(Town).Product, Bank);
    EXPECT_EQ(Get(Town).Queue, (std::vector{Bank, Housing}));
}


// After a building, a unit, and nothing real, each without a queue
TEST_F(FTownsTurnTest, WhatComesNextIsUpToTheLeader)
{
    const auto GetNext = [this](ETownLeader Leader, const FProduct & Product)
    {
        Towns = Make();
        Towns->SetLeader(Merlin, Leader);
        const FCityId Town = AddWithProduct(Product);
        Grow();
        return Get(Town).Product;
    };
    const FProduct Smithy = FProduct::Make(EBuilding::Smithy);
    EXPECT_EQ(GetNext(ETownLeader::Person, Smithy), Housing);
    EXPECT_EQ(GetNext(ETownLeader::Person, FProduct::Make(Ship)), FProduct::Make(Ship));
    EXPECT_EQ(GetNext(ETownLeader::Person, TradeGoods), TradeGoods);
    EXPECT_EQ(GetNext(ETownLeader::PersonWithVizier, Smithy), Undecided);
    EXPECT_EQ(GetNext(ETownLeader::PersonWithVizier, FProduct::Make(Ship)), Undecided);
    EXPECT_EQ(GetNext(ETownLeader::PersonWithVizier, TradeGoods), TradeGoods);
    EXPECT_EQ(GetNext(ETownLeader::Computer, Smithy), Undecided);
    EXPECT_EQ(GetNext(ETownLeader::Computer, FProduct::Make(Ship)), Undecided);
    EXPECT_EQ(GetNext(ETownLeader::Computer, TradeGoods), Undecided);
}


TEST_F(FTownsTurnTest, AComputerPlayerMayUseAQueue)
{
    Towns->SetLeader(Raven, ETownLeader::Computer);
    const FProduct Smithy = FProduct::Make(EBuilding::Smithy);
    const FProduct Galley = FProduct::Make(Ship);
    const FProduct Bank = FProduct::Make(EBuilding::Bank);
    const FCityId Town = AddWithProduct(Smithy, 5, Home, Raven);
    ASSERT_EQ(Towns->SetQueue(Town, {Smithy, Galley, Bank, Housing}, Input), EActionResult::Done);
    const auto Finish = [&]
    {
        Edit(Town, [](FTown & Edited) { Edited.Production = 90; Edited.Output.Production = 10; });
        Grow();
    };
    Finish();
    EXPECT_EQ(Get(Town).Queue, (std::vector{Galley, Bank, Housing}));
    EXPECT_EQ(Get(Town).Product, Galley);
    Finish();
    EXPECT_EQ(Get(Town).Queue, (std::vector{Bank, Housing}));
    EXPECT_EQ(Units.Asked.back().Limit, 950);
    EXPECT_TRUE(Towns->GetUndecided(Raven).empty());
    Finish();
    EXPECT_EQ(Towns->GetUndecided(Raven), std::vector{Town});
    EXPECT_TRUE(Get(Town).Queue.empty());

    // Nothing real in it from the start
    ASSERT_EQ(Towns->SetQueue(Town, {TradeGoods}, Input), EActionResult::Done);
    Grow();
    EXPECT_EQ(Get(Town).Product, Undecided);
    EXPECT_TRUE(Get(Town).Queue.empty());
}


TEST_F(FTownsTurnTest, IndependentTownsAreLedByTheComputer)
{
    const FCityId Town = AddWithProduct(FProduct::Make(Ship), 5, Home, FWizardId());
    Grow();
    EXPECT_EQ(Get(Town).Product, Undecided);
    EXPECT_EQ(Units.Asked.back().Limit, 950);
}


TEST_F(FTownsTurnTest, UnitsFromATown)
{
    const auto GetUnit = [this](const std::vector<EBuilding> & Buildings, bool bHasAltar = false)
    {
        Towns = Make();
        const FCityId Town = AddWithProduct(FProduct::Make(Ship));
        for(const EBuilding Which : Buildings)
        {
            SetState(Town, Which);
        }
        if(bHasAltar)
        {
            Towns->SetEnchantment(Town, ECityEnchantment::AltarOfBattle, Merlin);
        }
        Grow();
        return Units.Asked.back();
    };
    const FNewUnit Plain = GetUnit({});
    EXPECT_EQ(Plain.Type, Ship);
    EXPECT_EQ(Plain.Owner, Merlin);
    EXPECT_EQ(Plain.Position, Home);
    EXPECT_TRUE(Plain.bIsFromTown);
    EXPECT_EQ(Plain.Experience, 0);
    EXPECT_EQ(Plain.Weapons, wq_Normal);
    EXPECT_EQ(Plain.Limit, 980);

    EXPECT_EQ(GetUnit({EBuilding::FightersGuild}).Experience, 20);
    EXPECT_EQ(GetUnit({EBuilding::FightersGuild, EBuilding::WarCollege}).Experience, 60);
    EXPECT_EQ(GetUnit({EBuilding::WarCollege}, true).Experience, 120);

    EXPECT_EQ(GetUnit({EBuilding::AlchemistsGuild}).Weapons, wq_Magic);
    PutAt(Home, [](FTownSquare & Square) { Square.Mineral = 6; });
    EXPECT_EQ(GetUnit({EBuilding::AlchemistsGuild}).Weapons, wq_Mithril);
    PutAt({{12, 21}, EPlane::Arcanus}, [](FTownSquare & Square) { Square.Mineral = 7; });
    EXPECT_EQ(GetUnit({EBuilding::AlchemistsGuild}).Weapons, wq_Adamantium);
    PutAt({{12, 21}, EPlane::Arcanus}, [](FTownSquare & Square) { Square.bHasWildGame = true; });
    EXPECT_EQ(GetUnit({EBuilding::AlchemistsGuild}).Weapons, wq_Mithril);
    EXPECT_EQ(GetUnit({}).Weapons, wq_Normal);
}


TEST_F(FTownsTurnTest, ComputerPlayersHaveFewerUnits)
{
    for(const ETownLeader Leader : {ETownLeader::Person, ETownLeader::PersonWithVizier, ETownLeader::Computer})
    {
        Towns = Make();
        Towns->SetLeader(Raven, Leader);
        AddWithProduct(FProduct::Make(Ship), 5, Home, Raven);
        Grow();
        EXPECT_EQ(Units.Asked.back().Limit, (Leader == ETownLeader::Computer) ? 950 : 980);
    }
}


TEST_F(FTownsTurnTest, AFullTownSaysAtOnceWhoHasToGo)
{
    Units.StackLimit = 2;
    const FUnitId Weakest = Units.Add(Soldier, Merlin, Home);
    for(int Index = 0; Index < 3; Index++)
    {
        Units.Add(Soldier, Merlin, Home);       // even then only one call for a new unit
    }
    Units.Add(Soldier, Merlin, FarAway);
    const FCityId Full = AddWithProduct(FProduct::Make(Ship));
    const FCityId WithRoom = AddWithProduct(FProduct::Make(Ship), 5, FarAway);
    const FCityId Builder = AddWithProduct(FProduct::Make(EBuilding::Smithy), 5, OnMyrror);
    for(int Index = 0; Index < 3; Index++)
    {
        Units.Add(Soldier, Merlin, OnMyrror);
    }
    const size_t CountBefore = Units.Units.size();

    struct FCall
    {
        FCityId Town;
        FUnitId Unit;
        size_t UnitCount = 0;       // at this moment
        bool operator==(const FCall &) const = default;
    };
    std::vector<FCall> Calls;
    Towns->Grow(Input, {.AfterTown = [&](FCityId Town) { Calls.push_back({Town, FUnitId(), Units.Units.size()}); },
        .HasNoRoom = [&](FUnitId Unit) { Calls.push_back({FCityId(), Unit, Units.Units.size()}); }, .ChooseProduct = {}, .TownIsGone = {}});
    EXPECT_EQ(Calls, (std::vector<FCall>{{FCityId(), Weakest, CountBefore + 1}, {Full, FUnitId(), CountBefore + 1}, {WithRoom, FUnitId(), CountBefore + 2},
        {Builder, FUnitId(), CountBefore + 2}}));
    EXPECT_TRUE(Units.Removed.empty());
}


TEST_F(FTownsTurnTest, WithoutANewUnitNobodyHasToGo)
{
    Units.StackLimit = 1;
    Units.bIsFull = true;
    Units.Add(Soldier, Merlin, Home);
    Units.Add(Soldier, Merlin, Home);
    const FCityId Town = AddWithProduct(FProduct::Make(Ship));
    Towns->Grow(Input, {.AfterTown = {}, .HasNoRoom = [](FUnitId) { ADD_FAILURE() << "no unit was created"; }, .ChooseProduct = {}, .TownIsGone = {}});
    EXPECT_EQ(Units.Asked.size(), 1U);
    ASSERT_EQ(GetReportKinds(), std::vector{EKind::TooManyUnits});
    EXPECT_EQ(Reports[0].Town, Town);
    EXPECT_EQ(Reports[0].Product, FProduct::Make(Ship));
    EXPECT_EQ(Get(Town).Production, 0);
}


TEST_F(FTownsTurnTest, NobodyIsRemovedWhenTheCallerDoesNothing)
{
    Units.StackLimit = 1;
    Units.Add(Soldier, Merlin, Home);
    AddWithProduct(FProduct::Make(Ship));
    Towns->Grow(Input, {});
    EXPECT_TRUE(Units.Removed.empty());
    EXPECT_EQ(Units.Units.size(), 2U);
}


// The settlers of the last people stand on a full square without a town.
TEST_F(FTownsTurnTest, AnAbandonedPlaceCanBeTooFull)
{
    Units.StackLimit = 1;
    const FUnitId Weakest = Units.Add(Soldier, Merlin, Home);
    const FCityId Empty = AddWithProduct(FProduct::Make(Settlers), 1);
    std::vector<FUnitId> Leaving;
    Towns->Grow(Input, {.AfterTown = {}, .HasNoRoom = [&](FUnitId Unit) { Leaving.push_back(Unit); EXPECT_EQ(Towns->Find(Empty), nullptr); },
        .ChooseProduct = {}, .TownIsGone = {}});
    EXPECT_EQ(Leaving, std::vector{Weakest});
}


TEST_F(FTownsTurnTest, TooManyUnits)
{
    for(int Index = 0; Index < 999; Index++)
    {
        Units.Add(Soldier, Raven, FarAway);
    }
    const FCityId Town = AddWithProduct(FProduct::Make(Ship));
    Grow();
    EXPECT_TRUE(Units.Asked.empty());
    ASSERT_EQ(GetReportKinds(), std::vector{EKind::TooManyUnits});
    EXPECT_EQ(Reports[0].Product, FProduct::Make(Ship));
    EXPECT_EQ(Get(Town).Production, 0);
    EXPECT_EQ(Get(Town).Product, TradeGoods);       // not repeated
}


// Units that died in this turn count, too: the limit is on what the module of the units says.
TEST_F(FTownsTurnTest, TooManyUnitsWithTheDead)
{
    Units.DeadCount = 998;
    AddWithProduct(FProduct::Make(Ship));
    Grow();
    ASSERT_EQ(GetReportKinds(), std::vector{EKind::ProductFinished});
    EXPECT_EQ(Units.GetCount(), 999);

    const FCityId Town = AddWithProduct(FProduct::Make(Ship), 5, FarAway);
    Grow();
    ASSERT_EQ(GetReportKinds(), std::vector{EKind::TooManyUnits});
    EXPECT_EQ(Reports[0].Town, Town);
    EXPECT_EQ(Units.Units.size(), 1U);
}


TEST_F(FTownsTurnTest, OnlyTheGrandVizierIsAskedForAProduct)
{
    const FCityId Chooser = Add(5, Home, [](FTown & Edited) { Edited.Product = FProduct{FProduct::EKind::Undecided}; });
    const FCityId Finishing = AddWithProduct(FProduct::Make(EBuilding::Smithy), 5, FarAway);
    const FCityId Trading = Add(5, OnMyrror);
    for(const ETownLeader Leader : {ETownLeader::Person, ETownLeader::Computer})
    {
        Towns->SetLeader(Merlin, Leader);
        Grow();
        EXPECT_TRUE(Choosing.empty());
    }
    Towns->SetLeader(Merlin, ETownLeader::PersonWithVizier);
    Edit(Finishing, [](FTown & Edited)
    {
        Edited.Product = FProduct::Make(EBuilding::Bank);
        Edited.Production = 5000;
        Edited.Queue.clear();
    });
    Edit(Trading, [](FTown & Edited) { Edited.Product = TradeGoods; Edited.Queue.clear(); });
    Visited.clear();
    Grow();
    EXPECT_EQ(Choosing, (std::vector{Chooser, Finishing}));
    EXPECT_EQ(Visited.size(), 3U);
}


TEST_F(FTownsTurnTest, TheVizierChoosesBeforeTheEnchantments)
{
    Towns->SetLeader(Merlin, ETownLeader::PersonWithVizier);
    const FCityId Town = Add(5, Home, [](FTown & Edited) { Edited.Product = FProduct{FProduct::EKind::Undecided}; });
    const FProduct Smithy = FProduct::Make(EBuilding::Smithy);
    int Count = 0;
    Towns->Grow(Input, {.AfterTown = [&](FCityId After) { EXPECT_EQ(Get(After).Product, Smithy); Count++; }, .HasNoRoom = {},
        .ChooseProduct = [&](FCityId Asked) { Edit(Asked, [&](FTown & Edited) { Edited.Product = Smithy; }); Count++; }, .TownIsGone = {}});
    EXPECT_EQ(Count, 2);
    EXPECT_EQ(Get(Town).Product, Smithy);
}


// Original bug: the next town has not had its turn yet, but has to choose.
TEST_F(FTownsTurnTest, WhenAllHaveLeftTheVizierLooksAtTheNextTown)
{
    Towns->SetLeader(Merlin, ETownLeader::PersonWithVizier);
    const FCityId Empty = AddWithProduct(FProduct::Make(Settlers), 1);
    const FCityId Next = AddWithProduct(FProduct::Make(EBuilding::Smithy), 5, FarAway);
    Grow();
    EXPECT_EQ(Towns->Find(Empty), nullptr);
    EXPECT_EQ(Choosing, std::vector{Next});

    // And when there is no next one
    Edit(Next, [](FTown & Edited) { Edited.Population = 1; Edited.Product = FProduct::Make(Settlers); Edited.Production = 90; Edited.Queue.clear(); });
    Choosing.clear();
    Visited.clear();
    Grow();
    EXPECT_TRUE(Towns->GetAll().empty());
    EXPECT_TRUE(Choosing.empty());
    EXPECT_TRUE(Visited.empty());
}


TEST_F(FTownsTurnTest, WhoeverIsGoneIsNamed)
{
    const FCityId Deserted = Add(0, Home, [](FTown & Edited) { Edited.Growth = 0; Edited.Name = "Exeter"; });
    Add(5, OnMyrror);       // is skipped after the outpost
    const FCityId Emptied = AddWithProduct(FProduct::Make(Settlers), 1, FarAway);
    const size_t UnitCount = Units.Units.size();
    std::vector<FTown> Seen;
    Towns->Grow(Input, {.AfterTown = {}, .HasNoRoom = {}, .ChooseProduct = {}, .TownIsGone = [&](const FTown & Town)
    {
        EXPECT_EQ(Towns->Find(Town.Id), nullptr);
        Seen.push_back(Town);
    }});
    ASSERT_EQ(Seen.size(), 2U);
    EXPECT_EQ(Seen[0].Id, Deserted);
    EXPECT_EQ(Seen[0].Name, "Exeter");
    EXPECT_EQ(Seen[0].Position, Home);
    EXPECT_EQ(Seen[1].Id, Emptied);
    EXPECT_EQ(Seen[1].Position, FarAway);
    EXPECT_EQ(Seen[1].Owner, Merlin);
    EXPECT_EQ(Seen[1].Population, 0);
    EXPECT_EQ(Units.Units.size(), UnitCount + 1);
}


TEST_F(FTownsTurnTest, JustBelowTheLimitTheUnitIsLostAndRepeated)
{
    Units.bIsFull = true;
    const FCityId Town = AddWithProduct(FProduct::Make(Settlers), 1);
    Grow();
    EXPECT_EQ(GetReportKinds(), std::vector{EKind::TooManyUnits});
    EXPECT_EQ(Get(Town).Population, 1);
    EXPECT_EQ(Get(Town).Production, 0);
    EXPECT_EQ(Get(Town).Queue.back(), Repeat);
}


// Original bug: not for a town of a wizard. The fortress can be gone.
TEST_F(FTownsTurnTest, TheLastPeopleOfAnIndependentCapitalStay)
{
    const auto DoStay = [this](FWizardId Owner, int Population, FMapPosition Position)
    {
        const FCityId Town = AddWithProduct(FProduct::Make(Settlers), Population, Position, Owner);
        Units.Asked.clear();
        Grow();
        const bool bStay = Units.Asked.empty();
        if(bStay)
        {
            EXPECT_EQ(Get(Town).Population, Population);
            EXPECT_EQ(Get(Town).Growth, 3);
            EXPECT_EQ(Get(Town).Production, 0);
            EXPECT_EQ(Get(Town).Product, Undecided);
            EXPECT_TRUE(Reports.empty());
        }
        if(Towns->Find(Town) != nullptr)
        {
            Towns->Destroy(Town);
        }
        return bStay;
    };
    for(const bool bHasFortress : {true, false})
    {
        Towns->SetCapital({Raven, Home, ERace::Barbarian, bHasFortress});
        EXPECT_TRUE(DoStay(FWizardId(), 1, Home));
        EXPECT_FALSE(DoStay(FWizardId(), 2, Home));
        EXPECT_FALSE(DoStay(FWizardId(), 1, OnMyrror));
        EXPECT_FALSE(DoStay(Raven, 1, Home));
    }

    // Without room for a unit nobody asks them.
    Units.DeadCount = 951 - static_cast<int>(Units.Units.size());
    Units.bIsFull = true;
    EXPECT_FALSE(DoStay(FWizardId(), 1, Home));
}


TEST_F(FTownsTurnTest, SettlersLeaveTheTown)
{
    const FCityId Town = AddWithProduct(FProduct::Make(Settlers));
    Grow();
    EXPECT_EQ(Get(Town).Population, 4);
    EXPECT_EQ(GetReportKinds(), std::vector{EKind::ProductFinished});
}


TEST_F(FTownsTurnTest, WhenAllHaveLeftTheNextTownLosesItsProduct)
{
    Towns->SetCapital({Merlin, Home, ERace::Barbarian});
    const FCityId Empty = AddWithProduct(FProduct::Make(Settlers), 1);
    const FProduct Smithy = FProduct::Make(EBuilding::Smithy);
    const FCityId Victim = AddWithProduct(Smithy, 5, FarAway);
    Edit(Victim, [=](FTown & Edited) { Edited.Queue = {Smithy, FProduct::Make(EBuilding::Bank), Housing}; Edited.Growth = 50; });
    Grow();
    EXPECT_EQ(Towns->Find(Empty), nullptr);
    EXPECT_EQ(Units.Units.size(), 1U);
    EXPECT_EQ(Get(Victim).Product, FProduct::Make(EBuilding::Bank));
    EXPECT_EQ(Get(Victim).Production, 0);
    EXPECT_EQ(Get(Victim).Growth, 50);
    EXPECT_FALSE(Get(Victim).Has(EBuilding::Smithy));
    EXPECT_EQ(Visited, std::vector{Victim});
}


TEST_F(FTownsTurnTest, AfterTownMayDestroyTheTown)
{
    Add(5);
    const FCityId Second = Add(5, FarAway);
    const FCityId Third = Add(5, OnMyrror);
    const auto DestroyFirst = [this](FCityId Town)
    {
        if(Visited.empty())
        {
            Towns->Destroy(Town);
        }
        Visited.push_back(Town);
    };
    Towns->Grow(Input, {.AfterTown = DestroyFirst, .HasNoRoom = {}, .ChooseProduct = {}, .TownIsGone = {}});
    EXPECT_EQ(Towns->GetAll(), (std::vector{Second, Third}));
    EXPECT_EQ(Visited.size(), 2U);
    EXPECT_EQ(Get(Second).Growth, 3);
    EXPECT_GT(Get(Third).Growth, 3);
}


TEST_F(FTownsTurnTest, WhatWasReplacedStandsAgain)
{
    const FCityId Town = Add(5);
    SetState(Town, EBuilding::Shrine, EBuildingState::Replaced);
    SetState(Town, EBuilding::Temple, EBuildingState::Removed);
    SetState(Town, EBuilding::Smithy, EBuildingState::Removed);
    Edit(Town, [](FTown & Edited) { Edited.bHasSoldBuilding = true; });
    Towns->ForgetRemovedBuildings();
    EXPECT_EQ(GetState(Town, EBuilding::Shrine), EBuildingState::Built);
    EXPECT_EQ(GetState(Town, EBuilding::Temple), EBuildingState::NotBuilt);
    EXPECT_EQ(GetState(Town, EBuilding::Smithy), EBuildingState::NotBuilt);
    EXPECT_TRUE(Get(Town).bHasSoldBuilding);
    EXPECT_EQ(Get(Town).Product, FProduct::Make(EBuilding::Bank));
}
