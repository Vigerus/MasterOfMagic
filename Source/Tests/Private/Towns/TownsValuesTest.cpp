// What follows from a town and the land around it

#include <optional>
#include <vector>

#include <gtest/gtest.h>

#include "SpellDefs.h"

#include "Towns/TownsFixture.h"

namespace
{

constexpr int Iron = 1;
constexpr int Coal = 2;
constexpr int Silver = 3;
constexpr int Gold = 4;
constexpr int Gems = 5;
constexpr int Mithril = 6;
constexpr int Adamantium = 7;
constexpr int Quork = 8;
constexpr int Crysx = 9;


// The town has 10 people, 5 of them on the fields.
class FTownsValuesTest : public FTownsTest
{
protected:
    FTownOutput GetOutput() const { return Towns->CalculateOutput(Town, Input); }
    int GetRebels() const { return Towns->GetRebels(Town, Input); }
    int GetGrowth() const { return Towns->GetPopulationGrowth(Town, Input).Growth; }

    void SetRace(ERace Race) { Edit(Town, [=](FTown & Edited) { Edited.Race = Race; }); }
    void SetPopulation(int Population) { Edit(Town, [=](FTown & Edited) { Edited.Population = Population; }); }
    void SetFarmers(int Farmers) { Edit(Town, [=](FTown & Edited) { Edited.Farmers = Farmers; }); }
    void SetFood(int Food) { Edit(Town, [=](FTown & Edited) { Edited.Output.Food = Food; }); }
    void SetProduct(const FProduct & Product) { Edit(Town, [=](FTown & Edited) { Edited.Product = Product; }); }
    void MakeIndependent() { Edit(Town, [=](FTown & Edited) { Edited.Owner = FWizardId(); }); }
    void Enchant(ECityEnchantment Enchantment) { Towns->SetEnchantment(Town, Enchantment, Raven); }
    void Disenchant(ECityEnchantment Enchantment) { Towns->SetEnchantment(Town, Enchantment, FWizardId()); }
    void SetMineral(int Mineral) { PutAt(Home, [=](FTownSquare & Square) { Square.Mineral = Mineral; }); }
    void AddNeighbor() { Add(1, {{12, 20}, EPlane::Arcanus}); }

    const FCityId Town = Add(10);
};

} // namespace


TEST_F(FTownsValuesTest, FarmersMakeFood)
{
    EXPECT_EQ(GetOutput().Food, 10);
    SetRace(ERace::Halfling);
    EXPECT_EQ(GetOutput().Food, 15);
    SetRace(ERace::Barbarian);
    for(const EBuildingState State : {EBuildingState::Built, EBuildingState::Replaced})
    {
        SetState(Town, EBuilding::AnimistsGuild, State);
        EXPECT_EQ(GetOutput().Food, 15);
    }
    SetState(Town, EBuilding::AnimistsGuild, EBuildingState::Removed);
    EXPECT_EQ(GetOutput().Food, 10);
    SetState(Town, EBuilding::ForestersGuild);
    EXPECT_EQ(GetOutput().Food, 12);
    Enchant(ECityEnchantment::Famine);
    EXPECT_EQ(GetOutput().Food, 6);
    SetState(Town, EBuilding::Granary);
    EXPECT_EQ(GetOutput().Food, 8);
    SetState(Town, EBuilding::FarmersMarket);
    EXPECT_EQ(GetOutput().Food, 11);
}


TEST_F(FTownsValuesTest, MoreFoodThanTheLandGivesCountsHalf)
{
    Map.Everywhere.FoodHalves = 1;                  // 21 quarters
    EXPECT_EQ(GetOutput().Food, 5 + (5 / 2));
    Enchant(ECityEnchantment::GaiasBlessing);       // 31 quarters
    EXPECT_EQ(GetOutput().Food, 7 + (3 / 2));
}


TEST_F(FTownsValuesTest, WildGameIsExtraFood)
{
    PutAt(Home, [](FTownSquare & Square) { Square.bHasWildGame = true; });
    PutAt(Corner, [](FTownSquare & Square) { Square.bHasWildGame = true; });
    EXPECT_EQ(GetOutput().Food, 12);
    AddNeighbor();
    EXPECT_EQ(GetOutput().Food, 11);
}


TEST_F(FTownsValuesTest, WorkersAndFarmersProduce)
{
    EXPECT_EQ(GetOutput().Production, ((5 * 4) + 5 + 1) / 2);
    for(const ERace Race : {ERace::Dwarf, ERace::Klackon})
    {
        SetRace(Race);
        EXPECT_EQ(GetOutput().Production, ((5 * 6) + 5 + 1) / 2);
    }
}


TEST_F(FTownsValuesTest, WhatRaisesProduction)
{
    const int Base = 13;
    const auto Expect = [&](EBuilding Which, int Percent)
    {
        SetState(Town, Which);
        EXPECT_EQ(GetOutput().Production, (Base * (100 + Percent)) / 100) << ToIndex(Which);
        SetState(Town, Which, EBuildingState::NotBuilt);
    };
    Expect(EBuilding::ForestersGuild, 25);
    Expect(EBuilding::Sawmill, 25);
    Expect(EBuilding::MinersGuild, 50);
    Expect(EBuilding::MechaniciansGuild, 50);

    Enchant(ECityEnchantment::Inspirations);
    EXPECT_EQ(GetOutput().Production, 2 * Base);
    SetState(Town, EBuilding::Oracle);      // or the curse also makes a rebel
    Enchant(ECityEnchantment::CursedLands);
    EXPECT_EQ(GetOutput().Production, Base);
    Disenchant(ECityEnchantment::Inspirations);
    EXPECT_EQ(GetOutput().Production, (Base + 1) / 2);
}


TEST_F(FTownsValuesTest, TheLandRaisesProduction)
{
    Map.Everywhere.ProductionPercent = 5;
    EXPECT_EQ(GetOutput().Production, (13 * 205) / 100);
    Enchant(ECityEnchantment::GaiasBlessing);
    EXPECT_EQ(GetOutput().Production, (13 * 205) / 100);
    Map.Everywhere.bIsForest = true;
    EXPECT_EQ(GetOutput().Production, (13 * 310) / 100);

    // 11 of the 21 squares are shared, each gives 10 / 2.
    AddNeighbor();
    EXPECT_EQ(GetOutput().Production, (13 * (100 + (10 * 10) + (11 * 5))) / 100);
}


TEST_F(FTownsValuesTest, CorruptedLandGivesNothing)
{
    Map.Everywhere.bIsCorrupted = true;
    Map.Everywhere.ProductionPercent = 5;
    Map.Everywhere.bHasWildGame = true;
    EXPECT_EQ(GetOutput().Food, 5);
    EXPECT_EQ(GetOutput().Production, 13);
    EXPECT_EQ(Towns->GetMaximumPopulation(Town, Input), 0);
}


TEST_F(FTownsValuesTest, HalfOfWhatIsSharedAlsoWithAnOutpostOfAnotherWizard)
{
    EXPECT_EQ(Towns->GetMaximumPopulation(Town, Input), 21);
    const FCityId Outpost = *Towns->Found({{10, 24}, EPlane::Arcanus}, ERace::Barbarian, Raven, Input);
    EXPECT_EQ(Towns->GetMaximumPopulation(Town, Input), ((18 * 4) + (3 * 2)) / 4);
    Towns->Destroy(Outpost);
    Towns->Found(OnMyrror, ERace::Barbarian, Raven, Input);
    EXPECT_EQ(Towns->GetMaximumPopulation(Town, Input), 21);
}


TEST_F(FTownsValuesTest, NothingIsSharedAcrossTheEdge)
{
    const FCityId West = Add(1, {{1, 5}, EPlane::Arcanus});
    Add(1, {{58, 5}, EPlane::Arcanus});
    EXPECT_EQ(Towns->GetMaximumPopulation(West, Input), 21);

    // The squares in the west are marked by two others, so there it counts.
    Add(1, {{1, 7}, EPlane::Arcanus});
    const FCityId East = *Towns->FindAt({{58, 5}, EPlane::Arcanus});
    EXPECT_EQ(Towns->GetMaximumPopulation(East, Input), ((19 * 4) + (2 * 2)) / 4);
}


TEST_F(FTownsValuesTest, NoLandAboveTheMap)
{
    const FCityId North = Add(1, {{30, 0}, EPlane::Arcanus});
    EXPECT_EQ(Towns->GetMaximumPopulation(North, Input), 13);
    const FCityId South = Add(1, {{30, 38}, EPlane::Arcanus});
    EXPECT_EQ(Towns->GetMaximumPopulation(South, Input), 18);
}


TEST_F(FTownsValuesTest, PeoplePayTaxes)
{
    EXPECT_EQ(GetOutput().Gold, 0);
    Wizards->SetTaxRate(Merlin, 3);     // 30 % rebels
    EXPECT_EQ(GetOutput().Gold, (7 * 3) / 2);
    SetRace(ERace::Dwarf);
    EXPECT_EQ(GetOutput().Gold, 2 * ((7 * 3) / 2));
    MakeIndependent();
    SetRace(ERace::Barbarian);
    EXPECT_EQ(GetOutput().Gold, 10);
}


TEST_F(FTownsValuesTest, WhatRaisesGold)
{
    MakeIndependent();
    const auto Expect = [&](EBuilding Which, int Expected)
    {
        SetState(Town, Which);
        EXPECT_EQ(GetOutput().Gold, Expected) << ToIndex(Which);
        SetState(Town, Which, EBuildingState::NotBuilt);
    };
    Expect(EBuilding::Marketplace, 15);
    Expect(EBuilding::Bank, 15);
    Expect(EBuilding::MerchantsGuild, 20);

    Enchant(ECityEnchantment::Prosperity);
    EXPECT_EQ(GetOutput().Gold, 20);
}


TEST_F(FTownsValuesTest, TradeIsLimitedByTheNumberOfPeople)
{
    MakeIndependent();
    Map.TradePercent = 20;
    EXPECT_EQ(GetOutput().Gold, 12);
    SetRace(ERace::Nomad);
    EXPECT_EQ(GetOutput().Gold, 13);
}


TEST_F(FTownsValuesTest, RoadsBringTrade)
{
    Wizards->SetTaxRate(Merlin, 2);
    SetPopulation(20);
    SetFarmers(10);
    ASSERT_EQ(GetOutput().Gold, 16);
    const FCityId Other = Add(24, FarAway);
    EXPECT_EQ(GetOutput().Gold, 16);
    Map.Roads.push_back({Home, FarAway});
    EXPECT_EQ(GetOutput().Gold, (16 * 112) / 100);      // of the same race
    Edit(Other, [](FTown & Edited) { Edited.Race = ERace::Orc; });
    EXPECT_EQ(GetOutput().Gold, (16 * 124) / 100);
}


TEST_F(FTownsValuesTest, GoldInTheGround)
{
    SetMineral(Silver);
    EXPECT_EQ(GetOutput().Gold, 2);
    SetMineral(Gold);
    EXPECT_EQ(GetOutput().Gold, 3);
    SetMineral(Gems);
    EXPECT_EQ(GetOutput().Gold, 5);
    SetState(Town, EBuilding::MinersGuild);
    EXPECT_EQ(GetOutput().Gold, 7);
    SetRace(ERace::Dwarf);
    EXPECT_EQ(GetOutput().Gold, 15);
    AddNeighbor();
    EXPECT_EQ(GetOutput().Gold, 7);
    PutAt(Home, [](FTownSquare & Square) { Square.bHasWildGame = true; });
    EXPECT_EQ(GetOutput().Gold, 0);
    SetMineral(Iron);
    PutAt(Home, [](FTownSquare & Square) { Square.bHasWildGame = false; });
    EXPECT_EQ(GetOutput().Gold, 0);
}


TEST_F(FTownsValuesTest, TradeGoodsAreHalfOfTheProductionBeforeTheBonus)
{
    SetProduct(TradeGoods);
    EXPECT_EQ(GetOutput().Gold, 13 / 2);
    FTownBonus Bonus;
    Bonus.Production = 200;
    Towns->SetBonus(Merlin, Bonus);
    EXPECT_EQ(GetOutput().Production, 26);
    EXPECT_EQ(GetOutput().Gold, 13 / 2);
}


TEST_F(FTownsValuesTest, GoldStopsAt255)
{
    Map.Everywhere.Mineral = Gems;
    SetRace(ERace::Dwarf);
    SetState(Town, EBuilding::MerchantsGuild);
    EXPECT_EQ(GetOutput().Gold, 255);
}


TEST_F(FTownsValuesTest, OtherValuesStartAgainAfter255)
{
    Map.Everywhere.Mineral = Crysx;
    Map.Everywhere.ProductionPercent = 100;
    SetRace(ERace::Dwarf);
    EXPECT_EQ(GetOutput().Power, 21 * 10);
    EXPECT_EQ(GetOutput().Production, (18 * 22) % 256);
    SetState(Town, EBuilding::MinersGuild);
    EXPECT_EQ(GetOutput().Power, (21 * 15) % 256);
    Building(EBuilding::MinersGuild).Upkeep = 300;
    EXPECT_EQ(GetOutput().Upkeep, 300 % 256);
}


TEST_F(FTownsValuesTest, ComputerPlayersGetABonus)
{
    Wizards->SetTaxRate(Merlin, 2);
    SetState(Town, EBuilding::Library);
    SetState(Town, EBuilding::Shrine);
    Building(EBuilding::Library).Upkeep = 5;
    const FTownOutput Before = GetOutput();
    Towns->SetBonus(Raven, {900, 900, 900, 900, 900, 900, 900});
    EXPECT_EQ(GetOutput(), Before);
    Towns->SetBonus(Merlin, {100, 200, 300, 400, 50, 500, 600});
    EXPECT_EQ(GetOutput(), (FTownOutput{Before.Food * 2, Before.Production * 3, Before.Gold * 4, Before.Upkeep / 2, Before.Research * 5, Before.Power * 6}));
    Towns->SetBonus(Merlin, {100, 3000, 100, 100, 100, 100, 100});
    EXPECT_EQ(GetOutput().Food, (Before.Food * 30) % 256);
    MakeIndependent();
    EXPECT_EQ(GetOutput().Food, Before.Food);
}


TEST_F(FTownsValuesTest, BuildingsCostUpkeep)
{
    Building(EBuilding::Shrine).Upkeep = 1;
    Building(EBuilding::Temple).Upkeep = 2;
    Building(EBuilding::Bank).Upkeep = 4;
    SetState(Town, EBuilding::Shrine, EBuildingState::Replaced);
    SetState(Town, EBuilding::Temple);
    SetState(Town, EBuilding::Bank, EBuildingState::Removed);
    EXPECT_EQ(GetOutput().Upkeep, 3);
}


TEST_F(FTownsValuesTest, Research)
{
    const auto Expect = [&](EBuilding Which, int Expected)
    {
        SetState(Town, Which);
        EXPECT_EQ(GetOutput().Research, Expected) << ToIndex(Which);
    };
    Expect(EBuilding::Library, 2);
    Expect(EBuilding::SagesGuild, 5);
    Expect(EBuilding::University, 10);
    Expect(EBuilding::WizardsGuild, 18);
    MakeIndependent();
    EXPECT_EQ(GetOutput().Research, 0);
    EXPECT_EQ(GetOutput().Power, 0);
}


TEST_F(FTownsValuesTest, PowerOfBuildings)
{
    const auto Expect = [&](EBuilding Which, int Expected)
    {
        SetState(Town, Which);
        EXPECT_EQ(GetOutput().Power, Expected) << ToIndex(Which);
    };
    Expect(EBuilding::Shrine, 1);
    Expect(EBuilding::Temple, 3);
    Expect(EBuilding::Parthenon, 6);
    Expect(EBuilding::Cathedral, 10);
    Expect(EBuilding::AnimistsGuild, 13);
    Expect(EBuilding::WizardsGuild, 16);
    Enchant(ECityEnchantment::DarkRituals);
    EXPECT_EQ(GetOutput().Power, 26);
    Wizards->AddRetort(Merlin, ERetort::DivinePower);
    EXPECT_EQ(GetOutput().Power, 36);
    Input.bIsManaShort = true;
    EXPECT_EQ(GetOutput().Power, 0);
}


TEST_F(FTownsValuesTest, InfernalPowerAlsoHelps)
{
    SetState(Town, EBuilding::Cathedral);
    Wizards->AddRetort(Merlin, ERetort::InfernalPower);
    EXPECT_EQ(GetOutput().Power, 6);
}


TEST_F(FTownsValuesTest, PowerOfPeople)
{
    SetPopulation(11);
    SetRace(ERace::DarkElf);
    EXPECT_EQ(GetOutput().Power, 11);
    for(const ERace Race : {ERace::HighElf, ERace::Beastman, ERace::Draconian})
    {
        SetRace(Race);
        EXPECT_EQ(GetOutput().Power, 5);
    }
    SetRace(ERace::Troll);
    EXPECT_EQ(GetOutput().Power, 0);
}


TEST_F(FTownsValuesTest, PowerOfTheCapital)
{
    Wizards->AddBook(Merlin, sbr_Nature);
    Wizards->AddBook(Merlin, sbr_Chaos);
    Towns->SetCapital({Merlin, FarAway, ERace::Barbarian});
    EXPECT_EQ(GetOutput().Power, 0);
    Towns->SetCapital({Merlin, Home, ERace::Barbarian});
    EXPECT_EQ(GetOutput().Power, 2);
    Towns->SetCapital({Merlin, OnMyrror, ERace::Barbarian});
    EXPECT_EQ(GetOutput().Power, 0);
    EXPECT_EQ(Towns->CalculateOutput(Add(1, OnMyrror), Input).Power, 7);
}


TEST_F(FTownsValuesTest, WithoutItsFortressACapitalIsStillOne)
{
    Wizards->AddBook(Merlin, sbr_Nature);
    Tables.Races[static_cast<size_t>(ToIndex(ERace::Orc))].Unrest[static_cast<size_t>(ToIndex(ERace::Barbarian))] = 20;
    Towns->SetCapital({Merlin, Home, ERace::Orc, true});
    const FTownOutput Output = GetOutput();
    const int Rebels = GetRebels();
    Towns->SetCapital({Merlin, Home, ERace::Orc, false});
    EXPECT_EQ(GetOutput(), Output);
    EXPECT_EQ(GetRebels(), Rebels);
    EXPECT_EQ(Output.Power, 1);
    EXPECT_GT(Rebels, 0);
}


TEST_F(FTownsValuesTest, PowerInTheGround)
{
    SetMineral(Mithril);
    EXPECT_EQ(GetOutput().Power, 1);
    SetMineral(Adamantium);
    EXPECT_EQ(GetOutput().Power, 2);
    SetMineral(Quork);
    EXPECT_EQ(GetOutput().Power, 3);
    SetMineral(Crysx);
    EXPECT_EQ(GetOutput().Power, 5);
    SetState(Town, EBuilding::MinersGuild);
    EXPECT_EQ(GetOutput().Power, 7);
    PutAt(Home, [](FTownSquare & Square) { Square.bHasNightshade = true; });
    EXPECT_EQ(GetOutput().Power, 0);
}


TEST_F(FTownsValuesTest, TheMoonHelpsOneSide)
{
    SetState(Town, EBuilding::Cathedral);
    SetState(Town, EBuilding::WizardsGuild);
    const auto GetPower = [this](bool bIsGoodMoon, bool bIsBadMoon)
    {
        Input.bIsGoodMoon = bIsGoodMoon;
        Input.bIsBadMoon = bIsBadMoon;
        return GetOutput().Power;
    };
    EXPECT_EQ(GetPower(true, true), 7);
    Wizards->AddBook(Merlin, sbr_Life);
    EXPECT_EQ(GetPower(true, false), 11);
    EXPECT_EQ(GetPower(false, true), 5);
    Wizards->AddBook(Merlin, sbr_Death);
    EXPECT_EQ(GetPower(true, false), 9);
    EXPECT_EQ(GetPower(false, true), 9);
}


TEST_F(FTownsValuesTest, TaxesAndOtherRacesCauseUnrest)
{
    EXPECT_EQ(GetRebels(), 0);
    Wizards->SetTaxRate(Merlin, 4);
    EXPECT_EQ(GetRebels(), 4);
    Tables.Races[static_cast<size_t>(ToIndex(ERace::Orc))].Unrest[static_cast<size_t>(ToIndex(ERace::Barbarian))] = 2;
    Towns->SetCapital({Merlin, FarAway, ERace::Orc});
    EXPECT_EQ(GetRebels(), 6);
    Enchant(ECityEnchantment::Famine);
    EXPECT_EQ(GetRebels(), 9);
    Wizards->SetTaxRate(Merlin, 6);
    EXPECT_EQ(GetRebels(), 10);
    Enchant(ECityEnchantment::StreamOfLife);
    EXPECT_EQ(GetRebels(), 0);
}


TEST_F(FTownsValuesTest, WhatCalmsThePeople)
{
    Wizards->SetTaxRate(Merlin, 6);     // 75 %
    const auto Expect = [&](EBuilding Which, EBuildingState State, int Expected)
    {
        SetState(Town, Which, State);
        EXPECT_EQ(GetRebels(), Expected) << ToIndex(Which);
    };
    Expect(EBuilding::Shrine, EBuildingState::Replaced, 6);
    Expect(EBuilding::Temple, EBuildingState::Built, 5);
    Expect(EBuilding::Parthenon, EBuildingState::Built, 4);
    Expect(EBuilding::Cathedral, EBuildingState::Built, 3);
    Expect(EBuilding::Oracle, EBuildingState::Replaced, 3);
    Expect(EBuilding::Oracle, EBuildingState::Built, 1);
    Expect(EBuilding::AnimistsGuild, EBuildingState::Replaced, 1);
    Expect(EBuilding::AnimistsGuild, EBuildingState::Built, 0);

    Enchant(ECityEnchantment::EvilPresence);
    EXPECT_EQ(GetRebels(), 4);
    Wizards->AddBook(Merlin, sbr_Death);
    EXPECT_EQ(GetRebels(), 0);
}


TEST_F(FTownsValuesTest, DivinePowerCalmsMore)
{
    Wizards->SetTaxRate(Merlin, 6);
    Wizards->AddRetort(Merlin, ERetort::DivinePower);
    SetState(Town, EBuilding::Shrine);
    EXPECT_EQ(GetRebels(), 6);
    SetState(Town, EBuilding::Temple);
    EXPECT_EQ(GetRebels(), 4);
}


TEST_F(FTownsValuesTest, EnchantmentsAndUnrest)
{
    Wizards->SetTaxRate(Merlin, 4);
    const auto Expect = [&](ECityEnchantment Enchantment, int Expected)
    {
        Enchant(Enchantment);
        EXPECT_EQ(GetRebels(), Expected) << ToIndex(Enchantment);
        Disenchant(Enchantment);
    };
    Expect(ECityEnchantment::DarkRituals, 5);
    Expect(ECityEnchantment::Pestilence, 6);
    Expect(ECityEnchantment::CursedLands, 5);
    Expect(ECityEnchantment::GaiasBlessing, 2);
    Enchantments.Add(Merlin, EOverlandEnchantment::JustCause);
    EXPECT_EQ(GetRebels(), 3);
}


TEST_F(FTownsValuesTest, WastingAndArmageddonForgetWhatCalmedBefore)
{
    Wizards->SetTaxRate(Merlin, 4);
    SetState(Town, EBuilding::Oracle);
    ASSERT_EQ(GetRebels(), 2);
    Enchantments.Add(Merlin, EOverlandEnchantment::GreatWasting);
    Enchantments.Add(Merlin, EOverlandEnchantment::Armageddon);
    EXPECT_EQ(GetRebels(), 2);
    Enchantments.Add(Raven, EOverlandEnchantment::GreatWasting);
    EXPECT_EQ(GetRebels(), 5);
    Enchant(ECityEnchantment::GaiasBlessing);
    EXPECT_EQ(GetRebels(), 3);
    Enchantments.Add(Raven, EOverlandEnchantment::Armageddon);
    EXPECT_EQ(GetRebels(), 4);
}


TEST_F(FTownsValuesTest, EverySecondSoldierCalmsOne)
{
    Wizards->SetTaxRate(Merlin, 4);
    Units.Add(Soldier, Merlin, Home);
    Units.Add(Soldier, Raven, Home);
    Units.Add(Soldier, Merlin, FarAway);
    Units.Add(EUnitType::MagicSpirit, Merlin, Home);
    Units.Add(Soldier, Merlin, OnMyrror);
    Units.Units.back().bIsInTower = true;
    EXPECT_EQ(GetRebels(), 4);
    Units.Add(EUnitType::HeroBard, Merlin, Home);
    EXPECT_EQ(GetRebels(), 3);
}


TEST_F(FTownsValuesTest, TooManyFarmersMakeEverybodyAFarmer)
{
    Wizards->SetTaxRate(Merlin, 4);
    SetFarmers(8);
    const FTownOutput Output = GetOutput();
    EXPECT_EQ(Get(Town).Farmers, 8);                    // asking changes nothing
    EXPECT_EQ(Output.Food, 16);
    EXPECT_EQ(Output.Production, ((-2 * 4) + 10 + 1) / 2);

    Towns->Update(Town, Input);
    EXPECT_EQ(Get(Town).Farmers, 10);
    EXPECT_EQ(Get(Town).Output, Output);
    EXPECT_EQ(GetOutput().Food, 20);

    SetFarmers(12);
    EXPECT_EQ(GetOutput().Food, 20);
}


TEST_F(FTownsValuesTest, AnOutpostGivesNothing)
{
    SetPopulation(0);
    SetState(Town, EBuilding::Shrine);
    Building(EBuilding::Shrine).Upkeep = 1;
    EXPECT_EQ(GetOutput(), (FTownOutput{0, 0, 0, 1, 0, 0}));
    EXPECT_EQ(GetGrowth(), 0);
}


TEST_F(FTownsValuesTest, MaximumPopulation)
{
    EXPECT_EQ(Towns->GetMaximumPopulation(Town, Input), 21);
    SetState(Town, EBuilding::Granary);
    EXPECT_EQ(Towns->GetMaximumPopulation(Town, Input), 23);
    SetState(Town, EBuilding::FarmersMarket);
    EXPECT_EQ(Towns->GetMaximumPopulation(Town, Input), 26);
    SetState(Town, EBuilding::ForestersGuild);
    EXPECT_EQ(Towns->GetMaximumPopulation(Town, Input), 26);
    Enchant(ECityEnchantment::GaiasBlessing);
    EXPECT_EQ(Towns->GetMaximumPopulation(Town, Input), 36);
    Enchant(ECityEnchantment::Famine);
    EXPECT_EQ(Towns->GetMaximumPopulation(Town, Input), 20);
}


TEST_F(FTownsValuesTest, MinimumFarmers)
{
    EXPECT_EQ(Towns->GetMinimumFarmers(Town, Input), 5);
    SetState(Town, EBuilding::ForestersGuild);
    EXPECT_EQ(Towns->GetMinimumFarmers(Town, Input), 4);
    Enchant(ECityEnchantment::Famine);
    EXPECT_EQ(Towns->GetMinimumFarmers(Town, Input), 9);
    Disenchant(ECityEnchantment::Famine);
    SetRace(ERace::Halfling);
    EXPECT_EQ(Towns->GetMinimumFarmers(Town, Input), 3);
    SetState(Town, EBuilding::Granary);
    EXPECT_EQ(Towns->GetMinimumFarmers(Town, Input), 2);
    SetState(Town, EBuilding::FarmersMarket);
    EXPECT_EQ(Towns->GetMinimumFarmers(Town, Input), 1);
    Map.Everywhere.bHasWildGame = true;
    EXPECT_EQ(Towns->GetMinimumFarmers(Town, Input), 0);
}


TEST_F(FTownsValuesTest, NeverMoreFarmersThanPeople)
{
    Map.Everywhere.FoodHalves = 0;
    SetPopulation(3);
    Enchant(ECityEnchantment::Famine);
    EXPECT_EQ(Towns->GetMinimumFarmers(Town, Input), 3);
}


TEST_F(FTownsValuesTest, Growth)
{
    EXPECT_EQ(GetGrowth(), 6);          // (21 - 10 + 1) / 2
    Tables.Races[static_cast<size_t>(ToIndex(ERace::Orc))].PopulationGrowth = -2;
    SetRace(ERace::Orc);
    EXPECT_EQ(GetGrowth(), 4);
    SetState(Town, EBuilding::Granary);
    EXPECT_EQ(GetGrowth(), 7);          // the land feeds 23
    SetState(Town, EBuilding::FarmersMarket);
    EXPECT_EQ(GetGrowth(), 11);
    Enchant(ECityEnchantment::StreamOfLife);
    EXPECT_EQ(GetGrowth(), 22);
    Input.GrowingTown = Town;
    EXPECT_EQ(GetGrowth(), 44);
    Enchant(ECityEnchantment::DarkRituals);
    EXPECT_EQ(GetGrowth(), 33);
    Input.GrowingTown = FCityId(999);
    EXPECT_EQ(GetGrowth(), 16);
}


TEST_F(FTownsValuesTest, HousingHelpsWithEveryWorker)
{
    SetProduct(Housing);
    EXPECT_EQ(GetGrowth(), 9);          // 50 %
    Wizards->SetTaxRate(Merlin, 1);
    EXPECT_EQ(GetGrowth(), 8);          // 40 %
    SetState(Town, EBuilding::Sawmill);
    EXPECT_EQ(GetGrowth(), 9);
    SetState(Town, EBuilding::BuildersHall);
    EXPECT_EQ(GetGrowth(), (6 * 165) / 100);
    SetPopulation(1);
    EXPECT_EQ(GetGrowth(), (10 * 175) / 100);
}


TEST_F(FTownsValuesTest, HungerAndLimits)
{
    SetFood(7);
    EXPECT_EQ(GetGrowth(), -15);
    SetPopulation(21);
    EXPECT_EQ(GetGrowth(), 0);          // exactly the maximum, so nobody starves
    SetPopulation(24);
    SetFood(24);
    Tables.Races[static_cast<size_t>(ToIndex(ERace::Barbarian))].PopulationGrowth = 4;
    EXPECT_EQ(GetGrowth(), 3);          // too many already, but more to come
    Tables.Races[static_cast<size_t>(ToIndex(ERace::Barbarian))].PopulationGrowth = -9;
    EXPECT_EQ(GetGrowth(), 0);
    SetPopulation(25);
    SetFood(25);
    Map.Everywhere.FoodHalves = 8;
    EXPECT_EQ(GetGrowth(), 0);
    Map.Everywhere.FoodHalves = 0;
    EXPECT_EQ(GetGrowth(), -25);
}


TEST_F(FTownsValuesTest, GrowthDependsOnTheOwner)
{
    Towns->SetBonus(Merlin, {250, 100, 100, 100, 100, 100, 100});
    EXPECT_EQ(GetGrowth(), 15);
    MakeIndependent();
    Settings.Difficulty = 3;
    EXPECT_EQ(GetGrowth(), 0);
    SetPopulation(7);
    EXPECT_EQ(GetGrowth(), 3);
    Settings.Difficulty = 2;
    EXPECT_EQ(GetGrowth(), 0);
}


TEST_F(FTownsValuesTest, Totals)
{
    const auto AddWithOutput = [this](FMapPosition Position, FWizardId Owner, const FTownOutput & Output)
    {
        Add(4, Position, [=](FTown & Edited)
        {
            Edited.Owner = Owner;
            Edited.Output = Output;
        });
    };
    SetPopulation(0);
    SetFood(0);
    AddWithOutput(FarAway, Merlin, {9, 1, 30, 10, 3, 4});
    AddWithOutput(OnMyrror, Merlin, {1, 1, 3, 10, 5, 6});
    AddWithOutput(Corner, Raven, {50, 50, 50, 5, 50, 50});
    const FTownTotals Totals = Towns->GetTotals(Merlin);
    EXPECT_EQ(Totals.Gold, 13);
    EXPECT_EQ(Totals.SpareFood, 2);
    EXPECT_EQ(Totals.SpareFoodHalves, 2);
    EXPECT_EQ(Totals.Research, 8);
    EXPECT_EQ(Totals.Power, 10);
}


TEST_F(FTownsValuesTest, UpkeepOfEveryEnchantment)
{
    const std::vector<int> Expected = {2, 10, 0, 4, 2, 5, 3, 5, 25, 5, 5, 5, 5, 5, 1, 5, 8, 3, 2, 2, 5, 2, 8, 5, 5};
    for(size_t Index = 0; Index < Expected.size(); Index++)
    {
        const ECityEnchantment Enchantment = static_cast<ECityEnchantment>(Index);
        Enchant(Enchantment);
        EXPECT_EQ(Towns->GetEnchantmentUpkeep(Raven), Expected[Index]) << Index;
        EXPECT_EQ(Towns->GetEnchantmentUpkeep(Town, Raven), Expected[Index]) << Index;
        EXPECT_EQ(Towns->GetEnchantmentUpkeep(Town, Merlin), 0);
        EXPECT_EQ(Towns->GetEnchantmentUpkeep(Merlin), 0);
        EXPECT_EQ(Towns->GetEnchantmentUpkeep(FWizardId()), 0);
        Disenchant(Enchantment);
    }
    Enchant(ECityEnchantment::Famine);
    const FCityId Other = Add(1, FarAway);
    Towns->SetEnchantment(Other, ECityEnchantment::EarthGate, Raven);
    Towns->SetEnchantment(Other, ECityEnchantment::WallOfFire, Merlin);
    Towns->SetNightshadeCount(Town, static_cast<int>(Raven.GetValue()));
    EXPECT_EQ(Towns->GetEnchantmentUpkeep(Raven), 10);
    EXPECT_EQ(Towns->GetEnchantmentUpkeep(Town, Raven), 5);
    EXPECT_EQ(Towns->GetEnchantmentUpkeep(Other, Raven), 5);
    EXPECT_EQ(Towns->GetEnchantmentUpkeep(Other, Merlin), 2);
}


TEST_F(FTownsValuesTest, IronMakesUnitsCheaper)
{
    const auto GetCost = [this] { return Towns->GetCost(Town, FProduct::Make(Soldier), Input); };
    Unit(Soldier).Cost = 90;
    EXPECT_EQ(GetCost(), 90);
    SetMineral(Iron);
    EXPECT_EQ(GetCost(), (90 * 95) / 100);
    SetMineral(Coal);
    EXPECT_EQ(GetCost(), 81);
    PutAt(Home, [](FTownSquare & Square) { Square.bHasWildGame = true; });
    EXPECT_EQ(GetCost(), 81);
    SetState(Town, EBuilding::MinersGuild);
    EXPECT_EQ(GetCost(), 72);
    SetRace(ERace::Dwarf);
    EXPECT_EQ(GetCost(), 54);
    AddNeighbor();
    EXPECT_EQ(GetCost(), 72);
    Map.Everywhere.Mineral = Coal;
    EXPECT_EQ(GetCost(), 45);           // not less than half
    EXPECT_EQ(Towns->GetCost(Town, FProduct::Make(EBuilding::Bank), Input), 100);
    EXPECT_EQ(Towns->GetCost(Town, FProduct::Make(Ship), Input), 60);
    for(const uint32_t Ability : {USA_FIREBALL, USA_DOOMBOLT})
    {
        Unit(Soldier).SpellAbilities = Ability;
        EXPECT_EQ(GetCost(), 90);
    }
    Unit(Soldier).SpellAbilities = 0;
    Unit(Soldier).Abilities = UA_PURIFY;
    EXPECT_EQ(GetCost(), 90);
}
