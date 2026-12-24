#include <algorithm>
#include <cstdint>
#include <optional>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "Units/UnitsFixture.h"

namespace
{

bool NeverResists(FUnitId)
{
    return false;
}

const FWizardId NoTimeStop;

} // namespace


TEST_F(FUnitsTest, ANewTurnGivesMovesAndEndsSomeOrders)
{
    struct FCase
    {
        EUnitOrder Before;
        EUnitOrder After;
        bool bIsFinished;
    };
    const std::vector<FCase> Cases =
    {
        {EUnitOrder::None, EUnitOrder::None, false},
        {EUnitOrder::Patrol, EUnitOrder::Patrol, true},
        {EUnitOrder::BuildRoad, EUnitOrder::BuildRoad, true},
        {EUnitOrder::Casting, EUnitOrder::Casting, true},
        {EUnitOrder::Wait, EUnitOrder::None, false},
        {EUnitOrder::ReachedDestination, EUnitOrder::None, false},
        {EUnitOrder::GoTo, EUnitOrder::GoTo, false},
        {EUnitOrder::Purify, EUnitOrder::Purify, false}
    };
    for(const FCase & Case : Cases)
    {
        const FUnitId Id = Add(Ship, Home, Merlin);
        Units->SetOrder(Id, Case.Before, {1, 2});
        Units->RefreshMoves(With(Merlin, EOverlandEnchantment::WindMastery));
        EXPECT_EQ(Get(Id).Order, Case.After);
        EXPECT_EQ(Get(Id).bIsFinished, Case.bIsFinished);
        EXPECT_EQ(Get(Id).Destination, (FMapSquare{1, 2}));
        EXPECT_EQ(Get(Id).Moves, 9);
        EXPECT_EQ(Get(Id).MovesLeft, 9);
    }
}


TEST_F(FUnitsTest, EveryTurnGivesExperience)
{
    const FUnitId Normal = AddSoldier(Merlin);
    const FUnitId Other = AddSoldier(Raven);
    const FUnitId Neutral = AddSoldier(FWizardId());
    const FUnitId Undead = AddSoldier(Merlin);
    const FUnitId Fantastic = Add(Monster, Home, Merlin);
    Units->SetMutations(Undead, UM_UNDEAD);
    Teach(Normal, 19, None);
    const auto GetExperience = [&]
    {
        std::vector<int> Result;
        for(const FUnitId Id : {Normal, Other, Neutral, Undead, Fantastic})
        {
            Result.push_back(Get(Id).Experience);
        }
        return Result;
    };

    Units->Train(None, NoTimeStop, NeverResists);
    EXPECT_EQ(GetExperience(), (std::vector<int>{20, 1, 1, 0, 0}));
    EXPECT_EQ(Get(Normal).Level, 1);

    Units->Train(None, Raven, NeverResists);
    EXPECT_EQ(GetExperience(), (std::vector<int>{20, 2, 1, 0, 0}));
}


TEST_F(FUnitsTest, TellsWhenAHeroReachesALevel)
{
    std::vector<FHeroReachedLevel> Reached;
    const FDelegateHandle Handle = Events.Add([&](const FGameEvent & Event) { Reached.push_back(std::get<FHeroReachedLevel>(Event)); });
    const FUnitId Own = AddHero(Merlin);
    const FUnitId Other = AddHero(Raven);
    const FUnitId Normal = AddSoldier(Merlin);
    for(const FUnitId Id : {Own, Other, Normal})
    {
        Teach(Id, 18, None);
    }
    Units->Train(None, NoTimeStop, NeverResists);
    EXPECT_TRUE(Reached.empty());
    Units->Train(None, NoTimeStop, NeverResists);
    Units->Train(None, NoTimeStop, NeverResists);

    ASSERT_EQ(Reached.size(), 2u);
    EXPECT_EQ(Reached[0].Wizard, Merlin);
    EXPECT_EQ(Reached[0].Hero, Own);
    EXPECT_EQ(Reached[0].Level, 1);
    EXPECT_EQ(Reached[1].Wizard, Raven);
    EXPECT_EQ(Reached[1].Hero, Other);
}


// The window opens at once and shows the unit.
TEST_F(FUnitsTest, HasTheNewLevelWhenItTells)
{
    std::vector<int> Seen;
    const FUnitId Hero = AddHero(Merlin);
    const FDelegateHandle Handle = Events.Add([&](const FGameEvent &)
    {
        Seen.push_back(Get(Hero).Level);
        Seen.push_back(Get(Hero).Experience);
    });
    Units->AddExperience(Hero, 119);
    Units->Train(None, NoTimeStop, NeverResists);
    EXPECT_EQ(Seen, (std::vector<int>{3, 120}));
}


TEST_F(FUnitsTest, StasisLastsUntilTheUnitResists)
{
    const FUnitId First = AddSoldier(Merlin);
    const FUnitId Second = AddSoldier(Merlin);
    AddSoldier(Merlin);
    Units->SetMutations(First, C_STASISINIT | CC_ARMOR);
    Units->SetMutations(Second, C_STASISLINGER);

    std::vector<FUnitId> Asked;
    const auto Train = [&](FUnitId Resisting)
    {
        Asked.clear();
        Units->Train(None, NoTimeStop, [&](FUnitId Id) { Asked.push_back(Id); return Id == Resisting; });
    };
    Train(FUnitId());
    EXPECT_EQ(Asked, std::vector<FUnitId>{Second});
    EXPECT_EQ(Get(First).Mutations, C_STASISLINGER | CC_ARMOR);
    EXPECT_EQ(Get(Second).Mutations, C_STASISLINGER);
    Train(Second);
    EXPECT_EQ(Asked, (std::vector<FUnitId>{First, Second}));
    EXPECT_EQ(Get(First).Mutations, C_STASISLINGER | CC_ARMOR);
    EXPECT_EQ(Get(Second).Mutations, 0);
    Train(First);
    EXPECT_EQ(Asked, std::vector<FUnitId>{First});
    EXPECT_EQ(Get(First).Mutations, CC_ARMOR);
}


TEST_F(FUnitsTest, HerbMasteryHealsInTheTraining)
{
    const FUnitId Own = AddSoldier(Merlin);
    const FUnitId Other = AddSoldier(Raven);
    const FUnitId Undead = AddSoldier(Merlin);
    const FUnitId OfDeath = Add(Monster, Home, Merlin);
    Units->SetMutations(Undead, UM_UNDEAD);
    for(const FUnitId Id : {Own, Other, Undead, OfDeath})
    {
        Units->SetDamage(Id, 3);
    }
    Units->Train(With(Merlin, EOverlandEnchantment::HerbMastery), Raven, NeverResists);     // also while time stands still
    EXPECT_EQ(Get(Own).Damage, 0);
    EXPECT_EQ(Get(Other).Damage, 3);
    EXPECT_EQ(Get(Undead).Damage, 3);
    EXPECT_EQ(Get(OfDeath).Damage, 3);
}


TEST_F(FUnitsTest, TheBestArmsmasterTrainsNormalUnits)
{
    const FUnitId Normal = AddSoldier(Merlin);
    const FUnitId Undead = AddSoldier(Merlin);
    const FUnitId Fantastic = Add(Monster, Home, Merlin);
    const FUnitId BelowThem = Add(Soldier, BelowHome, Merlin);
    Units->SetMutations(Undead, UM_UNDEAD);
    const FUnitId Weak = AddHero(Merlin, Bard, HSA_ARMSMASTER, 2);      // 6
    const FUnitId Strong = AddHero(Merlin, Sage, HSA_ARMSMASTER2, 1);   // 6, too
    AddHero(Merlin, EUnitType::HeroDwarf, HSA_ARMSMASTER, 3);           // 8

    Units->Train(None, NoTimeStop, NeverResists);
    EXPECT_EQ(Get(Normal).Experience, 1 + 8);
    EXPECT_EQ(Get(Undead).Experience, 8);
    EXPECT_EQ(Get(Fantastic).Experience, 8);
    EXPECT_EQ(Get(Fantastic).Level, 0);
    EXPECT_EQ(Get(BelowThem).Experience, 1);
    EXPECT_EQ(Get(Weak).Experience, 61);
    EXPECT_EQ(Get(Strong).Experience, 21);

    Units->Train(None, Raven, NeverResists);
    EXPECT_EQ(Get(Normal).Experience, 1 + 8);
    Units->SetPosition(BelowThem, Home, false);
    Units->Train(None, Merlin, NeverResists);
    EXPECT_EQ(Get(Normal).Experience, 1 + 8 + 1 + 8);
    EXPECT_EQ(Get(BelowThem).Experience, 1 + 1 + 8);
}


TEST_F(FUnitsTest, ASuperArmsmasterGivesThreePerLevel)
{
    AddHero(Merlin);        // in the same slot of another wizard
    const FUnitId Teacher = AddHero(Raven, Sage, HSA_ARMSMASTER2, 1);
    const FUnitId Student = Add(Soldier, Elsewhere, Raven);
    Units->SetPosition(Teacher, Elsewhere, false);
    Units->AddExperience(Student, 13);
    Units->Train(None, NoTimeStop, NeverResists);
    EXPECT_EQ(Get(Student).Experience, 13 + 1 + 6);
    EXPECT_EQ(Get(Student).Level, 1);
}


TEST_F(FUnitsTest, HealsOneInTwentyHits)
{
    Info(Ship).Hits = 50;
    const auto Heal = [&](int Damage, int Roll)
    {
        const FUnitId Id = Add(Ship, Home, Merlin);
        Units->SetDamage(Id, Damage);
        Random.Rolls = {Roll};
        Random.AskedSides.clear();
        Units->Heal(None, NoTimeStop, {});
        const int Result = Get(Id).Damage;
        Units->Remove(Id, EUnitLoss::Killed);
        return Result;
    };
    EXPECT_EQ(Heal(30, 10), 27);
    EXPECT_EQ(Heal(30, 11), 28);
    EXPECT_EQ(Heal(2, 1), 0);
    EXPECT_EQ(Heal(1, 20), 0);
    EXPECT_EQ(Heal(49, 20), 47);
    EXPECT_EQ(Random.AskedSides, std::vector<int>{20});

    // No roll without damage, or with more than there is
    EXPECT_EQ(Heal(0, 1), 0);
    EXPECT_EQ(Heal(50, 1), 50);
    EXPECT_TRUE(Random.AskedSides.empty());

    Info(Ship).Hits = 40;
    EXPECT_EQ(Heal(30, 20), 28);    // a full rate is no sure hit, but the roll always succeeds
}


TEST_F(FUnitsTest, HealsByTheHitsOfAllFigures)
{
    const FUnitId Damaged = AddSoldier(Merlin);
    Units->SetDamage(Damaged, 5);
    Random.Rolls = {6, 20};
    Units->Heal(None, NoTimeStop, {});
    EXPECT_EQ(Get(Damaged).Damage, 4);

    // More than there is to heal
    Units->SetDamage(Damaged, 1);
    Units->SetMutations(Add(Shaman, Home, Merlin), UM_UNDEAD);
    Info(Soldier).Hits = 3;
    Units->Heal(None, NoTimeStop, {});
    EXPECT_EQ(Get(Damaged).Damage, 0);
}


TEST_F(FUnitsTest, HealsFasterInATownOfItsOwn)
{
    const FUnitId InTown = Add(Ship, Home, Merlin);
    const FUnitId Foreign = Add(Ship, Home, Raven);
    const FUnitId WithAnimists = Add(Ship, Elsewhere, Merlin);
    const FUnitId Below = Add(Ship, BelowHome, Merlin);
    Units->SetPosition(Below, BelowHome, true);
    for(const FUnitId Id : {InTown, Foreign, WithAnimists, Below})
    {
        Units->SetDamage(Id, 10);
    }
    Random.Rolls = {10, 20, 3, 20};
    Units->Heal(None, NoTimeStop, {{Merlin, Home, false}, {Merlin, Elsewhere, true}});
    EXPECT_EQ(Random.AskedSides, (std::vector<int>{10, 20, 6, 20}));
    EXPECT_EQ(Get(InTown).Damage, 8);
    EXPECT_EQ(Get(Foreign).Damage, 9);
    EXPECT_EQ(Get(WithAnimists).Damage, 7);
    EXPECT_EQ(Get(Below).Damage, 9);
}


TEST_F(FUnitsTest, OnlyNineHealFasterInATown)
{
    for(int Index = 0; Index < 10; Index++)
    {
        Units->SetDamage(Add(Ship, Home, Merlin), 10);
    }
    Random.Rolls.assign(10, 1);
    Units->Heal(None, NoTimeStop, {{Merlin, Home, false}});
    std::vector<int> Expected(9, 10);
    Expected.push_back(20);
    EXPECT_EQ(Random.AskedSides, Expected);
}


TEST_F(FUnitsTest, AHealerCountsWithEightBitsAsTheOriginal)
{
    Info(Ship).Hits = 200;
    const FUnitId Id = Add(Ship, Home, Merlin);
    Add(Shaman, Home, Merlin);
    Units->SetDamage(Id, 156);      // -100
    Units->Heal(None, NoTimeStop, {});
    EXPECT_EQ(Get(Id).Damage, 116);
}


TEST_F(FUnitsTest, AHealerHealsTheWholeSquareOnce)
{
    const FUnitId Before = Add(Ship, Home, Merlin);
    const FUnitId Healer = Add(Shaman, Home, Merlin);
    const FUnitId SecondHealer = Add(Shaman, Home, Merlin);
    const FUnitId After = Add(Ship, Home, Merlin);
    const FUnitId Undead = Add(Ship, Home, Merlin);
    const FUnitId Away = Add(Ship, Elsewhere, Merlin);
    Units->SetMutations(Undead, UM_UNDEAD);
    for(const FUnitId Id : {Before, After, Undead, Away})
    {
        Units->SetDamage(Id, 10);
    }
    // Those after the healer heal as if it took 66 hits.
    Random.Rolls = {20, 20, 20};
    Units->Heal(None, NoTimeStop, {});
    EXPECT_EQ(Random.AskedSides, (std::vector<int>{20, 66, 20}));
    EXPECT_EQ(Get(Before).Damage, 10 - 1 - 4);
    EXPECT_EQ(Get(Healer).Damage, 0);
    EXPECT_EQ(Get(SecondHealer).Damage, 0);
    EXPECT_EQ(Get(After).Damage, 10 - 4 - 1);
    EXPECT_EQ(Get(Undead).Damage, 10);
    EXPECT_EQ(Get(Away).Damage, 9);
}


TEST_F(FUnitsTest, TimeStopLetsOnlyOneWizardHeal)
{
    const FUnitId Own = Add(Ship, Home, Merlin);
    const FUnitId Other = Add(Ship, Home, Raven);
    const FUnitId Healer = Add(Shaman, Home, Raven);
    Units->SetMutations(Healer, UM_UNDEAD);     // does not heal, but heals others
    Units->SetDamage(Own, 5);
    Units->SetDamage(Other, 5);
    Random.Rolls = {20, 20};
    Units->Heal(None, Merlin, {});
    EXPECT_EQ(Get(Own).Damage, 4);
    EXPECT_EQ(Get(Other).Damage, 5);
    Units->Heal(None, Raven, {});
    EXPECT_EQ(Get(Own).Damage, 0);
    EXPECT_EQ(Get(Other).Damage, 0);
}


TEST_F(FUnitsTest, CharmOfLifeHelpsHealing)
{
    const FUnitId Id = Add(Ship, Home, Merlin);
    Units->SetDamage(Id, 10);
    Random.Rolls = {5};
    Units->Heal(With(Merlin, EOverlandEnchantment::CharmOfLife), NoTimeStop, {});
    EXPECT_EQ(Get(Id).Damage, 8);       // 25 hits
}


TEST_F(FUnitsTest, MercenariesDependOnFame)
{
    const auto Roll = [&](int Fame, const std::vector<int> & Rolls)
    {
        Random.Rolls = Rolls;
        Random.AskedSides.clear();
        FMercenaryInput Input;
        Input.Wizard = Merlin;
        Input.bHasPlace = {true, false};
        Input.Turn = 30;
        Input.Fame = Fame;
        return Units->RollMercenaries(Input);
    };
    constexpr int SoldierRoll = ToIndex(Soldier) + 1;
    EXPECT_EQ(Roll(0, {60, SoldierRoll, 60}), (FMercenaryOffer{Soldier, 1, 1, 60}));
    EXPECT_EQ(Roll(0, {61, SoldierRoll, 91}), (FMercenaryOffer{Soldier, 3, 2, 225}));
    EXPECT_EQ(Roll(1, {90, SoldierRoll, 89}), (FMercenaryOffer{Soldier, 2, 3, 180}));
    EXPECT_EQ(Roll(1, {59, SoldierRoll, 60}), (FMercenaryOffer{Soldier, 2, 1, 120}));
    EXPECT_EQ(Random.AskedSides, (std::vector<int>{100, 198, 100}));

    // The price of one is rounded down, not that of all.
    Info(Soldier).Cost = 15;
    EXPECT_EQ(Roll(0, {61, SoldierRoll, 91}), (FMercenaryOffer{Soldier, 3, 2, 111}));
}


TEST_F(FUnitsTest, MercenariesDependOnWhatWasInMemory)
{
    FMercenaryInput Input;
    Input.Wizard = Merlin;
    Input.bHasPlace = {true, false};
    Input.Turn = 101;
    Input.LeftoverCost = 50;
    const std::vector<int> Rolls = {60, ToIndex(Soldier) + 1, 60};
    Random.Rolls = Rolls;
    EXPECT_EQ(Units->RollMercenaries(Input), (FMercenaryOffer{Soldier, 1, 1, 60}));

    // Too much: every attempt rolls a type, and no number of units.
    Input.LeftoverCost = 51;
    Random.Rolls = {60};
    Random.Rolls.insert(Random.Rolls.end(), 19, ToIndex(Soldier) + 1);
    Random.AskedSides.clear();
    EXPECT_EQ(Units->RollMercenaries(Input), std::nullopt);
    std::vector<int> Expected(20, NUM_UNIT_TYPES);
    Expected.front() = 100;
    EXPECT_EQ(Random.AskedSides, Expected);
}


TEST_F(FUnitsTest, WhoIsAMercenary)
{
    Info(EUnitType::BarbarianSettlers).Abilities = UA_CREATEOUTPOST;
    Info(EUnitType::DraconianSpearmen) = {.Race = ERace::Draconian, .Cost = 10};
    Info(EUnitType::DwarfSwordsmen) = {.Race = ERace::Dwarf, .Cost = 10, .RoadBuilding = 1};
    FMercenaryInput Input;
    Input.Wizard = Merlin;
    Input.Turn = 100;
    const auto CanCome = [&](EUnitType Type)
    {
        Random.Rolls = {1};
        Random.Rolls.insert(Random.Rolls.end(), 19, ToIndex(Type) + 1);
        Random.Rolls.push_back(1);
        Random.AskedSides.clear();
        const std::optional<FMercenaryOffer> Offer = Units->RollMercenaries(Input);
        EXPECT_EQ(Random.AskedSides.size(), Offer ? 3u : 20u);
        return Offer.has_value();
    };
    EXPECT_FALSE(CanCome(Soldier));             // no place on either plane
    Input.bHasPlace = {true, false};
    EXPECT_TRUE(CanCome(Soldier));
    EXPECT_FALSE(CanCome(EUnitType::DwarfSwordsmen));
    Add(Soldier, BelowHome, Raven);
    EXPECT_FALSE(CanCome(EUnitType::DwarfSwordsmen));
    Add(Soldier, BelowHome, Merlin);            // a unit is enough
    EXPECT_TRUE(CanCome(EUnitType::DwarfSwordsmen));
    EXPECT_TRUE(CanCome(EUnitType::DraconianSpearmen));

    for(const EUnitType Type : {Bard, Ship, Monster, EUnitType::BarbarianSettlers, EUnitType::NomadMagicians})
    {
        EXPECT_FALSE(CanCome(Type)) << ToIndex(Type);
    }
    Info(EUnitType::DraconianSpearmen).RoadBuilding = 1;
    EXPECT_FALSE(CanCome(EUnitType::DraconianSpearmen));

    for(const ERace Race : {ERace::Beastman, ERace::DarkElf, ERace::Draconian, ERace::Dwarf, ERace::Troll, ERace::HighElf})
    {
        Info(EUnitType::DwarfSwordsmen) = {.Race = Race, .Cost = 10};
        Input.Wizard = Raven;
        Input.bHasPlace = {true, false};
        Units = Make({});
        EXPECT_EQ(CanCome(EUnitType::DwarfSwordsmen), Race == ERace::HighElf) << ToIndex(Race);
        Input.bHasPlace = {false, true};
        EXPECT_EQ(CanCome(EUnitType::DwarfSwordsmen), Race != ERace::HighElf) << ToIndex(Race);
    }

    // Before turn 30 only the first roll is made.
    Input.Turn = 29;
    Random.Rolls = {1};
    Random.AskedSides.clear();
    EXPECT_EQ(Units->RollMercenaries(Input), std::nullopt);
    EXPECT_EQ(Random.AskedSides, std::vector<int>{100});
}
