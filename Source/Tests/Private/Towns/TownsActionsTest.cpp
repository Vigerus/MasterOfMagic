// What a player does with a town, what others do to it, and saving

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

#include <gtest/gtest.h>

#include "TownQueue.h"
#include "Towns/TownsFixture.h"

namespace
{

std::vector<uint8_t> Save(ITowns & Towns)
{
    FArchive Archive;
    Towns.Serialize(Archive);
    EXPECT_FALSE(Archive.HasError());
    return Archive.GetData();
}


bool Load(const std::vector<uint8_t> & Data, ITowns & Towns)
{
    FArchive Archive(Data);
    Towns.Serialize(Archive);
    return !Archive.HasError();
}

} // namespace


TEST_F(FTownsTest, ANewOutpost)
{
    Enchantments.Add(Raven, EOverlandEnchantment::Awareness);
    const std::optional<FCityId> Id = Towns->Found(FarAway, ERace::Gnoll, Merlin, Input);
    ASSERT_TRUE(Id.has_value());
    const FTown & Town = Get(*Id);
    EXPECT_TRUE(Town.IsOutpost());
    EXPECT_EQ(Town.Race, ERace::Gnoll);
    EXPECT_EQ(Town.Owner, Merlin);
    EXPECT_EQ(Town.Position, FarAway);
    EXPECT_EQ(Town.Growth, 3);
    EXPECT_EQ(Town.Product, Housing);
    EXPECT_EQ(Town.KnownBy, std::vector{Raven});
    EXPECT_TRUE(Town.Name.empty());
    EXPECT_EQ(Town.Output, FTownOutput());
    EXPECT_EQ(Towns->FindAt(FarAway), Id);
    EXPECT_EQ(Towns->FindAt(Home), std::nullopt);
}


TEST_F(FTownsTest, NoMoreThan99Towns)
{
    for(int Index = 0; Index < 99; Index++)
    {
        EXPECT_TRUE(Towns->Found(FarAway, ERace::Gnoll, Merlin, Input).has_value());
    }
    EXPECT_FALSE(Towns->Found(FarAway, ERace::Gnoll, Merlin, Input).has_value());
    EXPECT_EQ(Towns->GetAll().size(), 99U);
}


TEST_F(FTownsTest, ADestroyedTownIsGoneAndTheOthersKeepTheirIds)
{
    const FCityId First = Add(1);
    const FCityId Second = Add(2, FarAway);
    const FCityId Third = Add(3, OnMyrror);
    Towns->Destroy(Second);
    EXPECT_EQ(Towns->Find(Second), nullptr);
    EXPECT_EQ(Towns->GetAll(), (std::vector{First, Third}));
    EXPECT_EQ(Get(Third).Population, 3);
    EXPECT_NE(Add(1, FarAway), Second);
}


TEST_F(FTownsTest, SimpleChanges)
{
    const FCityId Town = Add(5);
    Towns->SetName(Town, "Exeter");
    Towns->SetPopulation(Town, 21, 50);
    Towns->SetEnchantment(Town, ECityEnchantment::Famine, Raven);
    Towns->SetNightshadeCount(Town, 2);
    Towns->AddKnownBy(Town, Raven);
    Towns->AddKnownBy(Town, Raven);
    EXPECT_EQ(Get(Town).Name, "Exeter");
    EXPECT_EQ(Get(Town).Population, 21);
    EXPECT_EQ(Get(Town).Growth, 50);
    EXPECT_EQ(Get(Town).Size, 2);
    EXPECT_TRUE(Get(Town).Has(ECityEnchantment::Famine));
    EXPECT_EQ(Get(Town).NightshadeCount, 2);
    EXPECT_EQ(Get(Town).KnownBy, std::vector{Raven});
    Towns->SetEnchantment(Town, ECityEnchantment::Famine, FWizardId());
    EXPECT_FALSE(Get(Town).Has(ECityEnchantment::Famine));
}


TEST_F(FTownsTest, OneCapitalForEachWizard)
{
    EXPECT_EQ(Towns->GetCapital(Merlin), std::nullopt);
    Towns->SetCapital({Merlin, Home, ERace::Orc});
    Towns->SetCapital({Raven, FarAway, ERace::Gnoll});
    Towns->SetCapital({Merlin, OnMyrror, ERace::Orc});
    EXPECT_EQ(Towns->GetCapital(Merlin), (FCapital{Merlin, OnMyrror, ERace::Orc}));
    EXPECT_EQ(Towns->GetCapital(Raven), (FCapital{Raven, FarAway, ERace::Gnoll}));
}


TEST_F(FTownsTest, FarmersBetweenHungerAndRebels)
{
    Wizards->SetTaxRate(Merlin, 1);
    const FCityId Town = Add(10);
    EXPECT_EQ(Towns->SetFarmers(Town, 4, Input), EActionResult::NotPossible);
    EXPECT_EQ(Towns->SetFarmers(Town, 10, Input), EActionResult::NotPossible);
    EXPECT_EQ(Get(Town).Farmers, 5);
    EXPECT_EQ(Towns->SetFarmers(Town, 9, Input), EActionResult::Done);
    EXPECT_EQ(Get(Town).Farmers, 9);
    EXPECT_EQ(Get(Town).Output.Food, 18);
    EXPECT_EQ(Towns->SetFarmers(FCityId(999), 5, Input), EActionResult::NotPossible);
    EXPECT_EQ(Towns->SetFarmers(Add(0, FarAway), 0, Input), EActionResult::NotPossible);
}


TEST_F(FTownsTest, WithManyRebelsAllOthersMustBeFarmers)
{
    const FCityId Town = Add(10);
    Tables.Races[0].Unrest[0] = 7;
    EXPECT_EQ(Towns->SetFarmers(Town, 2, Input), EActionResult::NotPossible);
    EXPECT_EQ(Towns->SetFarmers(Town, 3, Input), EActionResult::Done);
}


TEST_F(FTownsTest, WhatATownCanProduce)
{
    const FCityId Town = Add(5);
    const auto Can = [&](const FProduct & Product, const std::vector<FProduct> & Queue = {}) { return Towns->CanProduce(Town, Product, Queue, Input); };

    EXPECT_TRUE(Can(TradeGoods));
    EXPECT_TRUE(Can(Housing));
    EXPECT_FALSE(Can(Undecided));
    EXPECT_FALSE(Can(Repeat));
    EXPECT_TRUE(Can(Repeat, {FProduct::Make(Ship)}));
    EXPECT_FALSE(Can(Repeat, {FProduct::Make(EBuilding::Shrine)}));
    EXPECT_FALSE(Can(FProduct::Make(EBuilding::None)));
    EXPECT_FALSE(Can(FProduct::Make(EBuilding::Housing)));
    EXPECT_FALSE(Can(FProduct::Make(EBuilding::Count)));

    EXPECT_FALSE(Can(FProduct::Make(EBuilding::Temple)));
    EXPECT_TRUE(Can(FProduct::Make(EBuilding::Temple), {FProduct::Make(EBuilding::Shrine)}));
    EXPECT_TRUE(Can(FProduct::Make(EBuilding::Shrine)));
    EXPECT_FALSE(Can(FProduct::Make(EBuilding::Shrine), {FProduct::Make(EBuilding::Shrine)}));
    SetState(Town, EBuilding::Shrine, EBuildingState::Replaced);
    EXPECT_FALSE(Can(FProduct::Make(EBuilding::Shrine)));
    EXPECT_TRUE(Can(FProduct::Make(EBuilding::Temple)));
    SetState(Town, EBuilding::Shrine, EBuildingState::Removed);
    EXPECT_TRUE(Can(FProduct::Make(EBuilding::Shrine)));
    EXPECT_FALSE(Can(FProduct::Make(EBuilding::Temple)));

    Tables.Races[0].CannotBuild = {EBuilding::Shrine};
    EXPECT_FALSE(Can(FProduct::Make(EBuilding::Shrine)));

    EXPECT_FALSE(Can(FProduct::Make(Soldier)));
    SetState(Town, EBuilding::Barracks);
    EXPECT_FALSE(Can(FProduct::Make(Soldier)));
    EXPECT_TRUE(Can(FProduct::Make(Soldier), {FProduct::Make(EBuilding::Smithy)}));
    Edit(Town, [](FTown & Edited) { Edited.Race = ERace::Orc; });
    EXPECT_FALSE(Can(FProduct::Make(Soldier), {FProduct::Make(EBuilding::Smithy)}));
    EXPECT_TRUE(Can(FProduct::Make(Ship)));
    Unit(EUnitType::HeroBard).Race = ERace::Any;
    EXPECT_FALSE(Can(FProduct::Make(EUnitType::HeroBard)));
}


TEST_F(FTownsTest, SomeBuildingsNeedTheRightLand)
{
    const auto Can = [this](FCityId Town, EBuilding Which) { return Towns->CanProduce(Town, FProduct::Make(Which), {}, Input); };
    const FCityId Town = Add(5);
    PutAt(Corner, [](FTownSquare & Square) { Square.Terrain = ETownTerrain::Forest; });
    EXPECT_FALSE(Can(Town, EBuilding::Sawmill));
    PutAt({{9, 18}, EPlane::Arcanus}, [](FTownSquare & Square) { Square.Terrain = ETownTerrain::Forest; });
    EXPECT_TRUE(Can(Town, EBuilding::Sawmill));
    PutAt({{9, 18}, EPlane::Arcanus}, [](FTownSquare & Square) { Square.bIsCorrupted = true; });
    EXPECT_FALSE(Can(Town, EBuilding::Sawmill));

    PutAt({{12, 20}, EPlane::Arcanus}, [](FTownSquare & Square) { Square.Terrain = ETownTerrain::Water; });
    EXPECT_FALSE(Can(Town, EBuilding::ShipwrightsGuild));
    PutAt({{11, 21}, EPlane::Arcanus}, [](FTownSquare & Square) { Square = {.bIsCorrupted = true, .Terrain = ETownTerrain::Water}; });
    EXPECT_TRUE(Can(Town, EBuilding::ShipwrightsGuild));
}


TEST_F(FTownsTest, WaterAtTheEdges)
{
    const auto AddAt = [this](int16_t X, int16_t Y) { return Add(5, {{X, Y}, EPlane::Arcanus}); };
    const auto Can = [this](FCityId Town) { return Towns->CanProduce(Town, FProduct::Make(EBuilding::ShipwrightsGuild), {}, Input); };
    const auto PutWater = [this](int16_t X, int16_t Y)
    {
        PutAt({{X, Y}, EPlane::Arcanus}, [](FTownSquare & Square) { Square.Terrain = ETownTerrain::Water; });
    };
    const FCityId West = AddAt(0, 10);
    PutWater(59, 11);
    EXPECT_TRUE(Can(West));
    const FCityId South = AddAt(30, 39);
    EXPECT_FALSE(Can(South));
    PutWater(30, 38);
    EXPECT_TRUE(Can(South));
    const FCityId North = AddAt(20, 0);
    PutWater(20, 2);
    EXPECT_TRUE(Can(North));        // two rows away, as in the original
}


TEST_F(FTownsTest, TheQueueMustBePossibleInItsOrder)
{
    const FCityId Town = Add(5);
    const FProduct Shrine = FProduct::Make(EBuilding::Shrine);
    const FProduct Temple = FProduct::Make(EBuilding::Temple);
    const auto Set = [&](const std::vector<FProduct> & Queue) { return Towns->SetQueue(Town, Queue, Input); };

    for(const std::vector<FProduct> & Wrong : std::vector<std::vector<FProduct>>{{}, {Shrine}, {Temple, Shrine, Housing}, {Housing, Shrine, Housing},
        {Shrine, Repeat}, {Repeat}, {Undecided}, {Shrine, Undecided}, std::vector<FProduct>(14, TradeGoods)})
    {
        EXPECT_EQ(Set(Wrong), EActionResult::NotPossible);
    }
    EXPECT_EQ(Get(Town).Product, FProduct::Make(EBuilding::Bank));
    EXPECT_EQ(Set({Shrine, Temple, Housing}), EActionResult::Done);
    EXPECT_EQ(Get(Town).Product, Shrine);
    EXPECT_EQ(Get(Town).Queue, (std::vector{Shrine, Temple, Housing}));
    EXPECT_EQ(Get(Town).Output, Towns->CalculateOutput(Town, Input));
    EXPECT_NE(Get(Town).Output.Production, 0);

    std::vector<FProduct> Longest(12, FProduct::Make(Ship));
    Longest.push_back(Repeat);
    EXPECT_EQ(Set(Longest), EActionResult::Done);
    Longest.insert(Longest.begin(), FProduct::Make(Ship));
    EXPECT_EQ(Set(Longest), EActionResult::NotPossible);
    EXPECT_EQ(Towns->SetQueue(FCityId(999), {Housing}, Input), EActionResult::NotPossible);
    EXPECT_EQ(Towns->SetQueue(Add(0, FarAway), {Housing}, Input), EActionResult::NotPossible);
}


TEST_F(FTownsTest, EditingAQueue)
{
    const FProduct Shrine = FProduct::Make(EBuilding::Shrine);
    const FProduct Unit = FProduct::Make(Ship);
    std::vector<FProduct> Queue = {Housing};
    ChangeLast(Queue);
    EXPECT_EQ(Queue, std::vector{TradeGoods});
    ChangeLast(Queue);
    EXPECT_EQ(Queue, std::vector{Housing});     // no unit to repeat
    RemoveProduct(Queue, 0);
    EXPECT_EQ(Queue, std::vector{Housing});

    EXPECT_TRUE(AddProduct(Queue, Unit));
    ChangeLast(Queue);
    EXPECT_EQ(Queue, (std::vector{Unit, Repeat}));
    ChangeLast(Queue);
    EXPECT_EQ(Queue, (std::vector{Unit, TradeGoods}));
    Queue.back() = Repeat;
    EXPECT_TRUE(AddProduct(Queue, Shrine));
    EXPECT_EQ(Queue, (std::vector{Unit, Shrine, TradeGoods}));

    Queue = {Shrine, Unit, Repeat};
    RemoveProduct(Queue, 0);
    EXPECT_EQ(Queue, (std::vector{Unit, Repeat}));
    RemoveProduct(Queue, 1);
    EXPECT_EQ(Queue, (std::vector{Unit, Repeat}));
    RemoveProduct(Queue, 0);
    EXPECT_EQ(Queue, std::vector{TradeGoods});

    while(Queue.size() < MaximumQueueLength)
    {
        EXPECT_TRUE(AddProduct(Queue, Unit));
    }
    const std::vector<FProduct> Full = Queue;
    EXPECT_FALSE(AddProduct(Queue, Unit));
    EXPECT_EQ(Queue, Full);
}


TEST_F(FTownsTest, AQueueIsMadeWhenItIsNeeded)
{
    const FCityId Town = Add(5);
    const auto Synchronize = [&](const FProduct & Product, const std::vector<FProduct> & Queue)
    {
        Edit(Town, [&](FTown & Edited) { Edited.Product = Product; Edited.Queue = Queue; });
        Towns->SynchronizeQueue(Town);
        EXPECT_EQ(Get(Town).Product, Product);
        return Get(Town).Queue;
    };
    const FProduct Bank = FProduct::Make(EBuilding::Bank);
    const FProduct Unit = FProduct::Make(Ship);
    EXPECT_EQ(Synchronize(Bank, {}), (std::vector{Bank, Housing}));
    EXPECT_EQ(Synchronize(Bank, {Bank, Unit, Repeat}), (std::vector{Bank, Unit, Repeat}));
    EXPECT_EQ(Synchronize(TradeGoods, {Bank, Housing}), std::vector{TradeGoods});
    EXPECT_EQ(Synchronize(Undecided, {}), std::vector{Housing});
    EXPECT_EQ(Synchronize(Unit, {}), (std::vector{Unit, Repeat}));
    Towns->SetLeader(Merlin, ETownLeader::PersonWithVizier);
    EXPECT_EQ(Synchronize(Unit, {}), (std::vector{Unit, Housing}));

    // Nothing is said about the product, as long as the queue has nothing impossible.
    EXPECT_EQ(Synchronize(Undecided, {}), std::vector{Housing});
    Towns->DropImpossibleProducts(Town, Input);
    EXPECT_EQ(Get(Town).Product, Undecided);
    Edit(Town, [&](FTown & Edited) { Edited.Queue = {FProduct::Make(EBuilding::Parthenon), Housing}; Edited.Product = Edited.Queue.front(); });
    Towns->DropImpossibleProducts(Town, Input);
    EXPECT_EQ(Get(Town).Queue, std::vector{Housing});
    EXPECT_EQ(Get(Town).Product, Housing);
}


TEST_F(FTownsTest, AQueueNeedsTheLandToo)
{
    const FCityId Town = Add(5);
    const std::vector<FProduct> Queue = {FProduct::Make(EBuilding::Sawmill), Housing};
    const FMapPosition Forest = {{9, 18}, EPlane::Arcanus};
    EXPECT_FALSE(Towns->HasLandFor(Town, EBuilding::Sawmill, Map));
    EXPECT_TRUE(Towns->HasLandFor(Town, EBuilding::Parthenon, Map));    // what else it needs does not count
    EXPECT_EQ(Towns->SetQueue(Town, Queue, Input), EActionResult::NotPossible);

    PutAt(Forest, [](FTownSquare & Square) { Square.Terrain = ETownTerrain::Forest; });
    EXPECT_TRUE(Towns->HasLandFor(Town, EBuilding::Sawmill, Map));
    EXPECT_EQ(Towns->SetQueue(Town, Queue, Input), EActionResult::Done);
    Towns->DropImpossibleProducts(Town, Input);
    EXPECT_EQ(Get(Town).Queue, Queue);

    PutAt(Forest, [](FTownSquare & Square) { Square.bIsCorrupted = true; });
    Towns->DropImpossibleProducts(Town, Input);
    EXPECT_EQ(Get(Town).Queue, std::vector{Housing});
    EXPECT_EQ(Get(Town).Product, Housing);
}


TEST_F(FTownsTest, BuyingCostsMoreAtTheStart)
{
    const FCityId Town = Add(5);
    const auto GetPrice = [&](int Production)
    {
        Edit(Town, [=](FTown & Edited) { Edited.Production = Production; });
        return Towns->GetCostToBuy(Town, Input);
    };
    EXPECT_EQ(GetPrice(0), 400);
    EXPECT_EQ(GetPrice(1), 297);
    EXPECT_EQ(GetPrice(32), 68 * 3);
    EXPECT_EQ(GetPrice(34), 66 * 2);        // half of what is left
    EXPECT_EQ(GetPrice(120), 0);
}


TEST_F(FTownsTest, Buying)
{
    const FCityId Town = Add(5);
    Edit(Town, [](FTown & Edited) { Edited.Production = 80; });
    Wizards->AddGold(Merlin, 39);
    EXPECT_EQ(Towns->Buy(Town, Input), EActionResult::NotEnoughGold);
    Wizards->AddGold(Merlin, 1);
    EXPECT_EQ(Towns->Buy(Town, Input), EActionResult::Done);
    EXPECT_EQ(Get(Town).Production, 100);
    EXPECT_EQ(Wizards->Get(Merlin).Gold, 0);
    EXPECT_EQ(Towns->Buy(Town, Input), EActionResult::NotPossible);

    Edit(Town, [](FTown & Edited) { Edited.Product = TradeGoods; });
    Edit(Town, [](FTown & Edited) { Edited.Production = 0; });
    EXPECT_EQ(Towns->Buy(Town, Input), EActionResult::NotPossible);
    Edit(Town, [](FTown & Edited) { Edited.Product = FProduct::Make(EBuilding::Bank); Edited.Owner = FWizardId(); });
    EXPECT_EQ(Towns->Buy(Town, Input), EActionResult::NotPossible);
    EXPECT_EQ(Towns->Buy(FCityId(999), Input), EActionResult::NotPossible);
}


TEST_F(FTownsTest, WhatCanBeSold)
{
    const FCityId Town = Add(5);
    const auto Ask = [&](EBuilding Which) { return Towns->CanSell(Town, Which); };
    EXPECT_EQ(Ask(EBuilding::Shrine).Result, ESellResult::NotThere);
    EXPECT_EQ(Ask(EBuilding::None).Result, ESellResult::NotThere);
    SetState(Town, EBuilding::Shrine);
    EXPECT_EQ(Ask(EBuilding::Shrine).Result, ESellResult::Possible);
    EXPECT_EQ(Ask(EBuilding::Shrine).Gold, 33);
    Building(EBuilding::Shrine).Cost = 2;
    EXPECT_EQ(Ask(EBuilding::Shrine).Gold, 1);
    SetState(Town, EBuilding::CityWalls);
    EXPECT_EQ(Ask(EBuilding::CityWalls).Gold, 16);

    Edit(Town, [](FTown & Edited) { Edited.Product = FProduct::Make(EBuilding::Temple); });
    EXPECT_EQ(Ask(EBuilding::Shrine).Result, ESellResult::NeededByProduct);
    SetState(Town, EBuilding::Temple);
    EXPECT_EQ(Ask(EBuilding::Shrine).Result, ESellResult::NeededByBuilding);
    EXPECT_EQ(Ask(EBuilding::Shrine).NeededBy, EBuilding::Temple);
    // The original names the next one in the list that is not replaced, also when it is not there.
    SetState(Town, EBuilding::Temple, EBuildingState::Replaced);
    SetState(Town, EBuilding::Parthenon, EBuildingState::Replaced);
    EXPECT_EQ(Ask(EBuilding::Shrine).NeededBy, EBuilding::Cathedral);

    EXPECT_EQ(Ask(EBuilding::Temple).Result, ESellResult::NotThere);
    Edit(Town, [](FTown & Edited) { Edited.bHasSoldBuilding = true; });
    EXPECT_EQ(Ask(EBuilding::CityWalls).Result, ESellResult::AlreadySoldOne);
}


TEST_F(FTownsTest, SellingChangesTheQueue)
{
    const FCityId Town = Add(5);
    SetState(Town, EBuilding::Shrine);
    SetState(Town, EBuilding::Smithy);
    Building(EBuilding::Shrine).Upkeep = 3;
    ASSERT_EQ(Towns->SetQueue(Town, {FProduct::Make(EBuilding::Temple), FProduct::Make(EBuilding::Parthenon), FProduct::Make(EBuilding::Bank), Housing}, Input),
        EActionResult::Done);
    ASSERT_EQ(Get(Town).Output.Upkeep, 3);

    EXPECT_EQ(Towns->Sell(Town, EBuilding::Shrine, Input), EActionResult::Done);
    EXPECT_EQ(Wizards->Get(Merlin).Gold, 33);
    EXPECT_EQ(GetState(Town, EBuilding::Shrine), EBuildingState::Removed);
    EXPECT_EQ(Get(Town).Queue, (std::vector{FProduct::Make(EBuilding::Bank), Housing}));
    EXPECT_EQ(Get(Town).Product, FProduct::Make(EBuilding::Bank));
    EXPECT_EQ(Get(Town).Output.Upkeep, 0);
    EXPECT_EQ(Towns->Sell(Town, EBuilding::Smithy, Input), EActionResult::NotPossible);
    Towns->AllowSelling(Raven);
    EXPECT_EQ(Towns->Sell(Town, EBuilding::Smithy, Input), EActionResult::NotPossible);
    Towns->AllowSelling(Merlin);
    EXPECT_EQ(Towns->Sell(Town, EBuilding::Smithy, Input), EActionResult::Done);
    EXPECT_EQ(Towns->Sell(FCityId(999), EBuilding::Smithy, Input), EActionResult::NotPossible);
}


TEST_F(FTownsTest, ANewOwnerStartsAgain)
{
    const FCityId Town = Add(5, Home, [this](FTown & Edited)
    {
        Edited.Production = 50;
        Edited.Queue = {Edited.Product, Housing};
        Edited.bHasSoldBuilding = true;
        Edited.NightshadeCount = 7;
        Edited.Enchantments[static_cast<size_t>(ToIndex(ECityEnchantment::Prosperity))] = Merlin;
        Edited.Enchantments[static_cast<size_t>(ToIndex(ECityEnchantment::Famine))] = Raven;
    });
    SetState(Town, EBuilding::Shrine);
    Towns->SetOwner(Town, Raven, Input);
    const FTown & Taken = Get(Town);
    EXPECT_EQ(Taken.Owner, Raven);
    EXPECT_EQ(Taken.Product, TradeGoods);
    EXPECT_TRUE(Taken.Queue.empty());
    EXPECT_EQ(Taken.Production, 0);
    EXPECT_FALSE(Taken.bHasSoldBuilding);
    EXPECT_EQ(Taken.NightshadeCount, 7);
    EXPECT_FALSE(Taken.Has(ECityEnchantment::Prosperity));
    EXPECT_TRUE(Taken.Has(ECityEnchantment::Famine));       // of the new owner, and stays
    EXPECT_EQ(Taken.Output.Power, 1);

    Towns->SetNightshadeCount(Town, static_cast<int>(Raven.GetValue()));
    Towns->SetOwner(Town, FWizardId(), Input);
    EXPECT_EQ(Get(Town).NightshadeCount, 0);
    EXPECT_FALSE(Get(Town).Has(ECityEnchantment::Famine));
}


TEST_F(FTownsTest, DamageRollsForEveryBuildingThatStands)
{
    const FCityId Town = Add(10);
    SetState(Town, EBuilding::Smithy);
    SetState(Town, EBuilding::Shrine, EBuildingState::Replaced);
    SetState(Town, EBuilding::Temple);
    SetState(Town, EBuilding::Bank);
    SetState(Town, EBuilding::Granary, EBuildingState::Removed);
    Random.Rolls = {31, 30, 1, 30};
    EXPECT_EQ(Towns->Damage(Town, 3, 30, Input), (std::vector{EBuilding::Temple, EBuilding::Bank, EBuilding::Granary}));
    EXPECT_EQ(Random.AskedSides, std::vector(4, 100));
    EXPECT_EQ(Get(Town).Population, 7);
    EXPECT_EQ(Get(Town).Size, 2);
    EXPECT_EQ(GetState(Town, EBuilding::Smithy), EBuildingState::Built);
    EXPECT_EQ(GetState(Town, EBuilding::Temple), EBuildingState::Removed);

    Towns->Damage(Town, 0, 0, Input);
    EXPECT_EQ(Random.AskedSides.size(), 4U);
}


TEST_F(FTownsTest, ABuildingThatIsNeededSurvives)
{
    const FCityId Town = Add(24);
    SetState(Town, EBuilding::Shrine);
    SetState(Town, EBuilding::Temple);
    Random.Rolls = {1, 100};
    EXPECT_TRUE(Towns->Damage(Town, 0, 50, Input).empty());
    EXPECT_EQ(Get(Town).Size, 5);
    EXPECT_FALSE(Towns->RemoveBuilding(Town, EBuilding::Shrine));
    EXPECT_TRUE(Towns->RemoveBuilding(Town, EBuilding::Temple));
    EXPECT_TRUE(Towns->RemoveBuilding(Town, EBuilding::Shrine));
    EXPECT_EQ(GetState(Town, EBuilding::Shrine), EBuildingState::Removed);
}


TEST_F(FTownsTest, WithoutPeopleTheTownIsGone)
{
    const FCityId Town = Add(3);
    Towns->Damage(Town, 3, 0, Input);
    EXPECT_EQ(Towns->Find(Town), nullptr);
    const FCityId Outpost = Add(0, FarAway);
    Towns->Damage(Outpost, 0, 0, Input);
    EXPECT_EQ(Towns->Find(Outpost), nullptr);
    EXPECT_TRUE(Reports.empty());
}


// A person is told, and the queue changes afterwards. A computer player has to choose again.
TEST_F(FTownsTest, DamageCanStopTheProduct)
{
    const std::vector<FProduct> Queue = {FProduct::Make(EBuilding::Temple), FProduct::Make(EBuilding::Bank), TradeGoods};
    const FCityId Town = Add(5, Home, [&](FTown & Edited) { Edited.Product = Queue[0]; Edited.Queue = Queue; Edited.Name = "Exeter"; });
    const FCityId Computers = Add(5, FarAway, [&](FTown & Edited) { Edited.Product = Queue[0]; Edited.Owner = Raven; });
    Towns->SetLeader(Raven, ETownLeader::Computer);
    for(const FCityId Hit : {Town, Computers})
    {
        SetState(Hit, EBuilding::Shrine);
        Random.Rolls.push_back(1);
        Towns->Damage(Hit, 0, 10, Input);
    }
    ASSERT_EQ(GetReportKinds(), std::vector{FTownReport::EKind::ProductImpossible});
    EXPECT_EQ(Reports[0].Town, Town);
    EXPECT_EQ(Reports[0].Owner, Merlin);
    EXPECT_EQ(Reports[0].Name, "Exeter");
    EXPECT_EQ(Reports[0].Product, Queue[0]);
    EXPECT_EQ(Get(Town).Product, Queue[0]);
    EXPECT_EQ(Get(Computers).Product, Undecided);
    EXPECT_EQ(Towns->GetUndecided(Raven), std::vector{Computers});
    EXPECT_TRUE(Towns->GetUndecided(Merlin).empty());

    Towns->ForgetRemovedBuildings();
    EXPECT_EQ(Get(Town).Product, Queue[0]);
    EXPECT_EQ(Get(Town).Queue, Queue);
    Towns->DropImpossibleProducts(Town, Input);
    EXPECT_EQ(Get(Town).Product, Queue[1]);
    EXPECT_EQ(Get(Town).Queue, (std::vector{Queue[1], Queue[2]}));
}


TEST_F(FTownsTest, DamageAndEveryLeader)
{
    const std::vector<FProduct> Queue = {FProduct::Make(EBuilding::Temple), FProduct::Make(EBuilding::Bank), Housing};
    const auto Hit = [&](std::optional<ETownLeader> Leader, const std::vector<FProduct> & Given)
    {
        Towns = Make();
        Reports.clear();
        if(Leader.has_value())
        {
            Towns->SetLeader(Merlin, *Leader);
        }
        const FCityId Town = Add(5, Home, [&](FTown & Edited) { Edited.Product = Queue[0]; Edited.Queue = Given; });
        SetState(Town, EBuilding::Shrine);
        Random.Rolls.push_back(1);
        Towns->Damage(Town, 0, 10, Input);
        return Town;
    };
    using EKind = FTownReport::EKind;
    // Nothing set: a person
    for(const std::optional<ETownLeader> Leader : {std::optional<ETownLeader>(), std::optional(ETownLeader::Person), std::optional(ETownLeader::PersonWithVizier)})
    {
        const FCityId Queued = Hit(Leader, Queue);
        EXPECT_EQ(GetReportKinds(), std::vector{EKind::ProductImpossible});
        EXPECT_EQ(Get(Queued).Product, Queue[0]);
        Towns->ForgetRemovedBuildings();
        Towns->DropImpossibleProducts(Queued, Input);
        EXPECT_EQ(Get(Queued).Queue, (std::vector{Queue[1], Queue[2]}));

        const FCityId WithoutQueue = Hit(Leader, {});
        EXPECT_EQ(GetReportKinds(), std::vector{EKind::ProductImpossible});
        EXPECT_EQ(Get(WithoutQueue).Product, Queue[0]);
        Towns->ForgetRemovedBuildings();
        Towns->DropImpossibleProducts(WithoutQueue, Input);
        EXPECT_EQ(Get(WithoutQueue).Product, Housing);
    }
    for(const std::vector<FProduct> & Given : {Queue, std::vector<FProduct>()})
    {
        const FCityId Town = Hit(ETownLeader::Computer, Given);
        EXPECT_TRUE(Reports.empty());
        EXPECT_EQ(Get(Town).Product, Undecided);
        EXPECT_TRUE(Get(Town).Queue.empty());
    }
    const FCityId Spared = Hit(ETownLeader::Computer, {});
    Edit(Spared, [&](FTown & Edited) { Edited.Product = Queue[1]; Edited.Queue = {Queue[1], Housing}; });
    Towns->Damage(Spared, 0, 0, Input);
    EXPECT_EQ(Get(Spared).Product, Queue[1]);
    EXPECT_EQ(Get(Spared).Queue.size(), 2U);
}


TEST_F(FTownsTest, SellingWhatAComputerPlayerNeeds)
{
    Towns->SetLeader(Merlin, ETownLeader::Computer);
    const FCityId Town = Add(5);
    SetState(Town, EBuilding::Shrine);
    ASSERT_EQ(Towns->SetQueue(Town, {FProduct::Make(EBuilding::Temple), FProduct::Make(EBuilding::Bank), Housing}, Input), EActionResult::Done);
    EXPECT_EQ(Towns->Sell(Town, EBuilding::Shrine, Input), EActionResult::Done);
    EXPECT_EQ(Get(Town).Product, Undecided);
    EXPECT_TRUE(Get(Town).Queue.empty());
}


TEST_F(FTownsTest, SavesTheLeaders)
{
    for(const ETownLeader Leader : {ETownLeader::Person, ETownLeader::PersonWithVizier, ETownLeader::Computer})
    {
        Towns = Make();
        Towns->SetLeader(Raven, ETownLeader::Computer);
        Towns->SetLeader(Raven, Leader);
        const FCityId Town = Add(5, Home, [this](FTown & Edited) { Edited.Owner = Raven; Edited.Product = FProduct::Make(Ship); Edited.Production = 90; });
        const std::unique_ptr<ITowns> Loaded = Make();
        ASSERT_TRUE(Load(Save(*Towns), *Loaded));
        Loaded->Grow(Input, {});
        const FProduct Expected = (Leader == ETownLeader::Person) ? FProduct::Make(Ship) : Undecided;
        EXPECT_EQ(Loaded->Find(Town)->Product, Expected);
        EXPECT_EQ(Units.Asked.back().Limit, (Leader == ETownLeader::Computer) ? 950 : 980);
    }
}


TEST_F(FTownsTest, RefusesLeadersThatDoNotExist)
{
    for(const int Leader : {-1, 0, 1, 2, 3})
    {
        Towns = Make();
        Towns->SetLeader(Merlin, static_cast<ETownLeader>(Leader));
        FArchive Archive;
        Towns->Serialize(Archive);
        EXPECT_EQ(Load(Archive.GetData(), *Make()), (Leader >= 0) && (Leader <= 2)) << Leader;
    }
}


TEST_F(FTownsTest, SavesEverything)
{
    Towns->SetCapital({Merlin, Home, ERace::Orc});
    Towns->SetCapital({Raven, FarAway, ERace::Gnoll, false});
    Towns->SetBonus(Merlin, {100, 200, 100, 100, 100, 100, 100});
    Towns->SetLeader(Raven, ETownLeader::Computer);
    const FCityId Town = Add(5, Home, [this](FTown & Edited)
    {
        Edited.Queue = {FProduct::Make(EBuilding::Bank), FProduct::Make(Ship), Repeat};
        Edited.KnownBy = {Raven};
        Edited.Name = "Exeter";
        Edited.Production = 12;
        Edited.Output = {1, 2, 3, 4, 5, 6};
    });
    const FCityId Other = Add(3, FarAway, [this](FTown & Edited) { Edited.Owner = Raven; Edited.Product = Housing; });

    const std::unique_ptr<ITowns> Loaded = Make();
    ASSERT_TRUE(Load(Save(*Towns), *Loaded));
    EXPECT_EQ(Loaded->GetAll(), (std::vector{Town, Other}));
    EXPECT_EQ(*Loaded->Find(Town), Get(Town));
    EXPECT_EQ(Loaded->GetCapital(Merlin), Towns->GetCapital(Merlin));
    EXPECT_EQ(Loaded->GetCapital(Raven), (FCapital{Raven, FarAway, ERace::Gnoll, false}));
    EXPECT_EQ(Loaded->CalculateOutput(Town, Input), Towns->CalculateOutput(Town, Input));
    EXPECT_NE(Loaded->CalculateOutput(Town, Input).Food, 10);
    Loaded->Grow(Input, {});
    EXPECT_EQ(Loaded->Find(Other)->Product, Undecided);
}


TEST_F(FTownsTest, RefusesDamagedSaves)
{
    Add(3);
    Towns->SetCapital({Merlin, Home, ERace::Orc});
    Towns->SetCapital({Raven, Home, ERace::Orc, false});
    Towns->SetLeader(Merlin, ETownLeader::PersonWithVizier);
    const std::vector<uint8_t> Good = Save(*Towns);
    const std::unique_ptr<ITowns> Loaded = Make();
    for(size_t Size = 0; Size < Good.size(); Size++)
    {
        EXPECT_FALSE(Load(std::vector<uint8_t>(Good.begin(), Good.begin() + static_cast<std::ptrdiff_t>(Size)), *Loaded)) << Size;
    }
    for(size_t Position = 0; Position < Good.size(); Position++)
    {
        std::vector<uint8_t> Damaged = Good;
        Damaged[Position] = static_cast<uint8_t>(Damaged[Position] ^ 0x81);
        EXPECT_FALSE(Load(Damaged, *Loaded)) << Position;
    }
}


TEST_F(FTownsTest, RefusesImpossibleValues)
{
    FTown Good;
    Good.Id = FCityId(1);
    Good.Population = 3;
    const auto CanLoad = [this](const std::vector<FTown> & All, const std::vector<FCapital> & Capitals = {})
    {
        const std::unique_ptr<ITowns> Source = Make();
        Source->TakeOver(All, Capitals);
        FArchive Archive;
        Source->Serialize(Archive);
        return Load(Archive.GetData(), *Make());
    };
    const auto CanLoadWith = [&](const FEdit & Change)
    {
        FTown Town = Good;
        Change(Town);
        return CanLoad({Town});
    };
    ASSERT_TRUE(CanLoad({Good}, {{Merlin, Home, ERace::Orc}}));
    EXPECT_FALSE(CanLoad({Good, Good}));
    EXPECT_FALSE(CanLoad({Good}, {{FWizardId(), Home, ERace::Orc}}));
    EXPECT_FALSE(CanLoad({Good}, {{Merlin, Home, ERace::Chaos}}));
    EXPECT_FALSE(CanLoadWith([](FTown & Town) { Town.Id = FCityId(); }));
    EXPECT_FALSE(CanLoadWith([](FTown & Town) { Town.Population = 26; }));
    EXPECT_FALSE(CanLoadWith([](FTown & Town) { Town.Population = -1; }));
    EXPECT_FALSE(CanLoadWith([](FTown & Town) { Town.Race = ERace::Any; }));
    EXPECT_FALSE(CanLoadWith([](FTown & Town) { Town.Buildings[5] = static_cast<EBuildingState>(4); }));
    EXPECT_FALSE(CanLoadWith([](FTown & Town) { Town.Product.Kind = static_cast<FProduct::EKind>(6); }));
    EXPECT_FALSE(CanLoadWith([](FTown & Town) { Town.Product = FProduct::Make(EBuilding::None); }));
    EXPECT_FALSE(CanLoadWith([](FTown & Town) { Town.Queue = {FProduct::Make(EBuilding::Housing)}; }));
    EXPECT_FALSE(CanLoadWith([](FTown & Town) { Town.Queue.resize(14); }));
}


TEST_F(FTownsTest, IdsOfTheOldGameAreNotGivenOutAgain)
{
    FTown Town;
    Town.Id = FCityId(500);
    Towns->TakeOver({Town}, {});
    EXPECT_EQ(Towns->GetAll(), std::vector{FCityId(500)});
    EXPECT_GT(Add(1).GetValue(), 500U);
}


TEST_F(FTownsTest, TheOldGameAddsAndTakesAwayTowns)
{
    const FCityId First = Add(3);
    const FCityId Second = Add(5, FarAway);
    FTown Copy = Get(First);
    Copy.Name = "Rivendell";
    const FCityId Third = Towns->Adopt(Copy);
    EXPECT_EQ(Towns->GetAll(), (std::vector{First, Second, Third}));
    Copy.Id = Third;
    EXPECT_EQ(Get(Third), Copy);

    Reports.clear();
    Towns->Forget(Second);
    EXPECT_EQ(Towns->GetAll(), (std::vector{First, Third}));
    EXPECT_TRUE(Reports.empty());
    Towns->Forget(Second);
    EXPECT_EQ(Towns->GetAll().size(), 2U);
    EXPECT_GT(Towns->Adopt(Copy).GetValue(), Third.GetValue());
}


TEST_F(FTownsTest, KnowsWhoLeads)
{
    EXPECT_EQ(Towns->GetLeader(Merlin), ETownLeader::Person);
    EXPECT_EQ(Towns->GetLeader(FWizardId()), ETownLeader::Computer);
    Towns->SetLeader(Merlin, ETownLeader::PersonWithVizier);
    Towns->SetLeader(Raven, ETownLeader::Computer);
    EXPECT_EQ(Towns->GetLeader(Merlin), ETownLeader::PersonWithVizier);
    EXPECT_EQ(Towns->GetLeader(Raven), ETownLeader::Computer);
}
