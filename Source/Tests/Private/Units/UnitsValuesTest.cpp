#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "Units/UnitsFixture.h"

TEST_F(FUnitsTest, GoldUpkeep)
{
    EXPECT_EQ(Units->GetGoldUpkeep(AddSoldier(Merlin)), 3);
    EXPECT_EQ(Units->GetGoldUpkeep(Add(Monster, Home, Merlin)), 0);
    EXPECT_EQ(Units->GetGoldUpkeep(AddHero(Merlin)), 4);
    EXPECT_EQ(Units->GetGoldUpkeep(AddHero(Raven, Bard, HSA_NOBLE)), 0);
    EXPECT_EQ(Units->GetGoldUpkeep(AddHero(Raven, EUnitType::HeroChosen)), 0);

    const FUnitId Undead = AddSoldier(Merlin);
    Units->SetMutations(Undead, UM_UNDEAD);
    EXPECT_EQ(Units->GetGoldUpkeep(Undead), 0);
}


TEST_F(FUnitsTest, TheUpkeepOfComputerPlayersIsRoundedDownForEachUnit)
{
    Units->SetUpkeepPercent(Raven, 50);
    Units->SetUpkeepPercent(Raven, 75);
    Units->SetUpkeepPercent(FWizardId(), 50);
    AddSoldier(Merlin);
    AddSoldier(Raven);
    AddSoldier(Raven);
    AddSoldier(FWizardId());
    EXPECT_EQ(Units->GetTotals(Merlin).GoldUpkeep, 3);
    EXPECT_EQ(Units->GetTotals(Raven).GoldUpkeep, 2 + 2);
    EXPECT_EQ(Units->GetTotals(FWizardId()).GoldUpkeep, 1);
}


TEST_F(FUnitsTest, ManaUpkeep)
{
    // Skeletons are type 165, without the bit 0x02 but with 0x20.
    const FUnitId Skeletons = Add(Monster, Home, Merlin);
    EXPECT_EQ(Units->GetManaUpkeep(Skeletons), 5);
    Units->SetMutations(Skeletons, UM_UNDEAD);
    EXPECT_EQ(Units->GetManaUpkeep(Skeletons), 7);

    // Spearmen of the Halflings are 89, without both, and so cost mana as well as gold.
    Info(EUnitType::HalflingSpearmen).Upkeep = 1;
    EXPECT_EQ(Units->GetManaUpkeep(Add(EUnitType::HalflingSpearmen, Home, Merlin)), 1);
    EXPECT_EQ(Units->GetManaUpkeep(AddSoldier(Merlin)), 0);

    Wizards->AddRetort(Raven, ERetort::Conjurer);
    EXPECT_EQ(Units->GetManaUpkeep(Add(Monster, Home, Raven)), 4);
}


TEST_F(FUnitsTest, EnchantmentsCostManaOnlyUpToTheFirstMissingOne)
{
    const FUnitId Id = AddSoldier(Merlin);
    const std::vector<std::pair<uint32_t, int>> Costs = {{0, 0}, {UE_FLIGHT, 0}, {0x1, 2}, {0x3, 4}, {0x7, 4}, {0xB, 4}, {0xF, 5}, {0xFFFFFFFF, 92}};
    for(const auto & [Enchantments, Mana] : Costs)
    {
        Units->SetEnchantments(Id, Enchantments);
        EXPECT_EQ(Units->GetManaUpkeep(Id), Mana) << Enchantments;
    }
}


TEST_F(FUnitsTest, TotalsOfAWizard)
{
    AddSoldier(Merlin);
    AddSoldier(Merlin);
    AddSoldier(Raven);
    Add(Monster, Home, Merlin);
    Units->SetMutations(AddSoldier(Merlin), UM_UNDEAD);
    AddHero(Merlin, Bard, HSA_NOBLE | HSA_LEGENDARY | HSA_SAGE, 2);
    AddHero(Merlin, Sage, HSA_SAGE2, 1);

    const FArmyTotals Totals = Units->GetTotals(Merlin);
    EXPECT_EQ(Totals.GoldUpkeep, 3 + 3 + 4);
    EXPECT_EQ(Totals.ManaUpkeep, 5 + 4);  // one of the heroes has a type that costs mana by mistake
    EXPECT_EQ(Totals.NormalUnits, 2);
    EXPECT_EQ(Totals.NobleHeroes, 1);
    EXPECT_EQ(Totals.SageResearch, (2 * 3) + (1 * 9));
    EXPECT_EQ(Totals.HeroFame, 0);
}


TEST_F(FUnitsTest, Fame)
{
    Wizards->AddFame(Merlin, 7);
    AddHero(Merlin, Bard, HSA_LEGENDARY | HSA_LEGENDARY2, 5);
    EXPECT_EQ(Units->GetFame(Merlin, None), 7);
    EXPECT_EQ(Units->GetFame(Merlin, With(Merlin, EOverlandEnchantment::JustCause)), 17);
    EXPECT_EQ(Units->GetFame(Merlin, With(Raven, EOverlandEnchantment::JustCause)), 7);
}


TEST_F(FUnitsTest, MovesFromSpellsAndItems)
{
    const FUnitId Id = AddSoldier(Merlin);
    const auto GetMoves = [&](uint32_t Enchantments, int Mutations)
    {
        Units->SetEnchantments(Id, Enchantments);
        Units->SetMutations(Id, static_cast<uint8_t>(Mutations));
        return Units->GetMoves(Id, None);
    };
    EXPECT_EQ(GetMoves(0, 0), 2);
    EXPECT_EQ(GetMoves(UE_FLIGHT, 0), 6);
    EXPECT_EQ(GetMoves(UE_WIND_WALKING, 0), 2);
    EXPECT_EQ(GetMoves(0, CC_FLIGHT), 4);
    EXPECT_EQ(GetMoves(UE_FLIGHT, CC_FLIGHT), 6);
    EXPECT_EQ(GetMoves(UE_FLIGHT | UE_ENDURANCE, 0), 8);
    EXPECT_EQ(GetMoves(UE_ENDURANCE, CC_FLIGHT), 6);
    Info(Soldier).Moves = 8;
    EXPECT_EQ(GetMoves(UE_FLIGHT, CC_FLIGHT), 8);

    const FUnitId Hero = AddHero(Merlin);
    GiveItem(Hero, IP_ENDURANCE, 2, 0);
    GiveItem(Hero, IP_FLIGHT | IP_ENDURANCE, 4, 2);
    Units->SetEnchantments(Hero, UE_ENDURANCE);
    EXPECT_EQ(Units->GetMoves(Hero, None), 6 + 2 + 2 + 4);
    Units->SetHeroItem(Hero, 1, FItemId(77));   // one that does not exist any more
    EXPECT_EQ(Units->GetMoves(Hero, None), 6 + 2 + 2 + 4);
}


TEST_F(FUnitsTest, WindMasteryIsForShipsOfAllWizards)
{
    const FUnitId Own = Add(Ship, Home, Merlin);
    const FUnitId Neutral = Add(Ship);
    Info(Ship).Moves = 5;
    FOverlandEnchantmentSet Winds = With(Merlin, EOverlandEnchantment::WindMastery);
    EXPECT_EQ(Units->GetMoves(Own, None), 5);
    EXPECT_EQ(Units->GetMoves(Own, Winds), 7);
    EXPECT_EQ(Units->GetMoves(Neutral, Winds), 2);
    EXPECT_EQ(Units->GetMoves(AddSoldier(Merlin), Winds), 2);

    Info(EUnitType::WarBears) = {.Moves = 5, .TransportCapacity = 2, .MoveFlags = MV_FLYING};     // a ship that flies
    EXPECT_EQ(Units->GetMoves(Add(EUnitType::WarBears, Home, Merlin), Winds), 7);

    Winds.Add(Raven, EOverlandEnchantment::WindMastery);
    EXPECT_EQ(Units->GetMoves(Own, Winds), 5);
    Winds.Add(FWizardId(100), EOverlandEnchantment::WindMastery);
    EXPECT_EQ(Units->GetMoves(Own, Winds), 2);
}


TEST_F(FUnitsTest, MaxHitsOfNormalUnits)
{
    const FUnitId Id = AddSoldier(Merlin);
    const std::vector<int> Bonuses = {0, 0, 0, 1, 1, 2, 3, 4, 5};
    for(int Level = 0; Level <= 8; Level++)
    {
        Edit(Id, [Level](FUnit & Unit) { Unit.Level = Level; });
        EXPECT_EQ(Units->GetMaxHits(Id, None), 1 + Bonuses[static_cast<size_t>(Level)]) << Level;
    }
    Edit(Id, [](FUnit & Unit) { Unit.Level = 1; });
    Units->SetEnchantments(Id, UE_HEROISM);
    EXPECT_EQ(Units->GetMaxHits(Id, None), 2);
    Units->SetEnchantments(Id, UE_LION_HEART | UE_BLACK_CHANNELS);
    EXPECT_EQ(Units->GetMaxHits(Id, None), 5);
    Edit(Id, [](FUnit & Unit) { Unit.Level = 6; Unit.Enchantments = UE_HEROISM; });
    EXPECT_EQ(Units->GetMaxHits(Id, None), 4);
}


TEST_F(FUnitsTest, CharmOfLifeGivesAQuarterButAtLeastOne)
{
    const FOverlandEnchantmentSet Charm = With(Merlin, EOverlandEnchantment::CharmOfLife);
    EXPECT_EQ(Units->GetMaxHits(AddSoldier(Merlin), Charm), 2);
    EXPECT_EQ(Units->GetMaxHits(Add(Ship, Home, Merlin), Charm), 25);
    EXPECT_EQ(Units->GetMaxHits(Add(Ship, Home, Raven), Charm), 20);
}


TEST_F(FUnitsTest, MaxHitsOfHeroes)
{
    for(int Level = 0; Level <= 8; Level++)
    {
        const std::vector<std::pair<uint32_t, int>> Bonuses =
        {
            {0, 0}, {HSA_CONSTITUTION, Level + 1}, {HSA_CONSTITUTION2, ((Level + 1) * 3) / 2}
        };
        for(const auto & [Abilities, Bonus] : Bonuses)
        {
            const FUnitId Hero = AddHero(Merlin, Bard, Abilities);
            GiveItem(Hero, IP_LION_HEART);
            Edit(Hero, [Level](FUnit & Unit) { Unit.Level = Level; });
            EXPECT_EQ(Units->GetMaxHits(Hero, None), 5 + Level + Bonus) << Level;
            Units->Remove(Hero, EUnitLoss::Killed);
        }
    }
}


TEST_F(FUnitsTest, AStackIsAsFastAsTheSlowestOrItsCarrier)
{
    const FUnitId Slow = AddSoldier(Merlin);
    const FUnitId Fast = AddSoldier(Merlin);
    const FUnitId Transport = Add(Ship, Home, Merlin);
    Units->SetMovesLeft(Slow, 1);
    Units->SetMovesLeft(Fast, 4);
    Units->SetMovesLeft(Transport, 3);
    EXPECT_EQ(Units->GetStackMoves(std::vector<FUnitId>()).MovesLeft, 0);
    EXPECT_EQ(Units->GetStackMoves({Fast}).MovesLeft, 4);
    EXPECT_EQ(Units->GetStackMoves({Fast, Slow}).MovesLeft, 1);
    EXPECT_EQ(Units->GetStackMoves({Slow, Transport, Fast}).MovesLeft, 3);

    // The first carrier counts
    Units->SetEnchantments(Fast, UE_WIND_WALKING);
    EXPECT_EQ(Units->GetStackMoves({Slow, Transport, Fast}).MovesLeft, 3);
    EXPECT_EQ(Units->GetStackMoves({Slow, Fast, Transport}).MovesLeft, 4);
}


TEST_F(FUnitsTest, HowAStackMoves)
{
    const FUnitId Walker = AddSoldier(Merlin);
    const FUnitId Flyer = AddSoldier(Merlin);
    const FUnitId Swimmer = AddSoldier(Merlin);
    const FUnitId Pathfinder = AddSoldier(Merlin);
    const FUnitId WindWalker = AddSoldier(Merlin);
    const FUnitId Ghost = AddSoldier(Merlin);
    const FUnitId Transport = Add(Ship, Home, Merlin);
    Units->SetEnchantments(Flyer, UE_FLIGHT);
    Units->SetEnchantments(Swimmer, UE_WATER_WALKING);
    Units->SetEnchantments(Pathfinder, UE_PATH_FINDING);
    Units->SetEnchantments(WindWalker, UE_WIND_WALKING);
    Units->SetEnchantments(Ghost, UE_WRAITH_FORM);

    // Forester, mountaineer, swimming, sailing, flying
    const auto GetFlags = [&](const std::vector<FUnitId> & Stack)
    {
        const FMoveAbilities Abilities = Units->GetStackMoves(Stack).Abilities;
        return std::vector<bool>{Abilities.bForester, Abilities.bMountaineer, Abilities.bSwimming, Abilities.bSailing, Abilities.bFlying};
    };
    using FFlags = std::vector<bool>;
    EXPECT_EQ(GetFlags({}), (FFlags{false, false, false, false, false}));
    EXPECT_EQ(GetFlags({Walker}), (FFlags{false, false, false, false, false}));
    EXPECT_EQ(GetFlags({Walker, Pathfinder}), (FFlags{true, true, false, false, false}));
    EXPECT_EQ(GetFlags({Flyer}), (FFlags{false, false, false, false, true}));
    EXPECT_EQ(GetFlags({Flyer, Walker}), (FFlags{false, false, false, false, false}));
    EXPECT_EQ(GetFlags({Swimmer}), (FFlags{false, false, true, false, false}));
    EXPECT_EQ(GetFlags({Swimmer, Flyer}), (FFlags{false, false, true, false, false}));
    EXPECT_EQ(GetFlags({Walker, WindWalker}), (FFlags{false, false, false, false, true}));
    EXPECT_EQ(GetFlags({Ghost}), (FFlags{true, true, true, false, false}));
    EXPECT_EQ(GetFlags({Walker, Transport}), (FFlags{false, false, false, true, false}));

    // Two ghosts that fly by nature, one also with the spell: this gives the original less than no swimmers.
    Info(EUnitType::WarBears) = {.MoveFlags = MV_FLYING, .Abilities = UA_NONCORPOREAL};
    const FUnitId FlyingGhost = Add(EUnitType::WarBears, Home, Merlin);
    const FUnitId EnchantedGhost = Add(EUnitType::WarBears, Home, Merlin);
    Units->SetEnchantments(EnchantedGhost, UE_FLIGHT);
    EXPECT_EQ(GetFlags({FlyingGhost, EnchantedGhost}), (FFlags{true, true, true, false, true}));

    // The original counts one with two ways to swim twice.
    Units->SetEnchantments(Swimmer, UE_WATER_WALKING | UE_WRAITH_FORM);
    EXPECT_EQ(GetFlags({Swimmer, Walker}), (FFlags{false, false, true, false, false}));
}


TEST_F(FUnitsTest, WhoNeedsAShip)
{
    const FUnitId Walker = AddSoldier(Merlin);
    const FUnitId Other = AddSoldier(Merlin);
    const FUnitId Hero = AddHero(Merlin);
    const FUnitId Transport = Add(Ship, Home, Merlin);
    const auto GetRiders = [&] { return Units->GetBoatRiders({Walker, Hero, Other, Transport}); };

    EXPECT_EQ(GetRiders(), (std::vector<FUnitId>{Walker, Hero, Other}));
    GiveItem(Hero, IP_WATER_WALKING);
    EXPECT_EQ(GetRiders(), (std::vector<FUnitId>{Walker, Other}));
    GiveItem(Hero, IP_FLIGHT);
    EXPECT_EQ(GetRiders(), (std::vector<FUnitId>{Walker, Other}));
    Units->SetMutations(Other, CC_FLIGHT);
    EXPECT_EQ(GetRiders(), std::vector<FUnitId>{Walker});
    Units->SetEnchantments(Walker, UE_WRAITH_FORM);
    EXPECT_EQ(GetRiders(), std::vector<FUnitId>{Walker});
    Units->SetEnchantments(Other, UE_WIND_WALKING);
    EXPECT_EQ(GetRiders(), std::vector<FUnitId>());
}


TEST_F(FUnitsTest, TheLastOfTheWeakestHasToGo)
{
    std::vector<FUnitId> Stack;
    for(int Index = 0; Index < 9; Index++)
    {
        Stack.push_back(AddSoldier(Merlin));
    }
    const FUnitId InTower = Add(Soldier, BelowHome, Merlin);
    Units->SetPosition(InTower, BelowHome, true);
    EXPECT_EQ(Units->FindWeakestOfTooMany(Home), std::nullopt);

    Stack.push_back(AddSoldier(Merlin));
    EXPECT_EQ(Units->FindWeakestOfTooMany(Home), Stack.back());
    Teach(Stack[9], 20, None);
    EXPECT_EQ(Units->FindWeakestOfTooMany(Home), Stack[8]);
    Units->SetEnchantments(Stack[8], UE_IMMOLATION);
    EXPECT_EQ(Units->FindWeakestOfTooMany(Home), Stack[7]);
    Units->SetMutations(Stack[2], UM_UNDEAD);
    EXPECT_EQ(Units->FindWeakestOfTooMany(Home), Stack[2]);
}
