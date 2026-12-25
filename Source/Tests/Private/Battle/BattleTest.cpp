#include "Battle.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "BattleSubsystem.h"
#include "RandomGenerator.h"

namespace
{

constexpr FWizardId Merlin(1);
constexpr FWizardId Raven(2);
constexpr EUnitType Soldier = EUnitType::HighManSwordsmen;
constexpr EUnitType Bowman = EUnitType::HighManBowmen;
constexpr EUnitType Catapult = EUnitType::Catapult;


class FBattleTest : public testing::Test
{
protected:
    FBattleTest()
    {
        for(FUnitTypeInfo & Info : UnitTypes)
        {
            Info.RangedType = rat_NONE;
        }
        SetType(Soldier, 5);
        SetType(Bowman, 1);
        FUnitTypeInfo & Shooter = UnitTypes[static_cast<size_t>(ToIndex(Bowman))];
        Shooter.Ranged = 4;
        Shooter.RangedType = rat_Bow;
        Shooter.Ammo = 8;
        SetType(Catapult, 1);
        UnitTypes[static_cast<size_t>(ToIndex(Catapult))].Abilities = UA_WALLCRUSHER;
        Setup.Sides[0].Wizard = Merlin;
        Setup.Sides[1].Wizard = Raven;
    }

    void SetType(EUnitType Type, int Melee)
    {
        FUnitTypeInfo & Info = UnitTypes[static_cast<size_t>(ToIndex(Type))];
        Info.Melee = Melee;
        Info.Defense = 1;
        Info.Resistance = 5;
        Info.Hits = 1;
        Info.Figures = 6;
        Info.Moves = 4;
    }

    void Add(EUnitType Type, FWizardId Owner, int X, int Y, int Moves = 4)
    {
        FBattleParticipant Participant;
        Participant.Unit.Type = Type;
        Participant.Unit.Owner = Owner;
        Participant.Unit.Moves = Moves;
        Participant.Square = {static_cast<int16_t>(X), static_cast<int16_t>(Y)};
        Setup.Units.push_back(Participant);
    }

    UBattle Start() { return UBattle(Setup, UnitTypes, Spells, Random); }

    static constexpr FBattleUnitId First{1};
    static constexpr FBattleUnitId Second{2};

    FUnitTypeTable UnitTypes = FUnitTypeTable(NUM_UNIT_TYPES);
    FSpellTable Spells = FSpellTable(static_cast<size_t>(ToIndex(ESpell::Count)));
    FRandom Random{4711};
    FBattleSetup Setup;
};

} // namespace


TEST_F(FBattleTest, StartsWithTheUnitsOfTheSetup)
{
    Add(Soldier, Merlin, 3, 4);
    Add(Bowman, Raven, 9, 4);
    const UBattle Battle = Start();
    ASSERT_EQ(Battle.GetUnits().size(), 2u);
    const FBattleUnit * Unit = Battle.Find(First);
    ASSERT_NE(Unit, nullptr);
    EXPECT_EQ(Unit->Id, First);
    EXPECT_EQ(Unit->Values.Melee, 5);
    EXPECT_EQ(Unit->Figures, 6);
    EXPECT_EQ(Unit->Square, (FBattleSquare{3, 4}));
    EXPECT_EQ(Battle.Find(FBattleUnitId(3)), nullptr);
    EXPECT_EQ(Battle.Find(FBattleUnitId()), nullptr);
    EXPECT_EQ(Battle.GetSide(EBattleSide::Defender).Wizard, Raven);
}


TEST_F(FBattleTest, AStrikeTakesMovesAndIsReported)
{
    Add(Soldier, Merlin, 3, 4);
    Add(Soldier, Raven, 4, 4);
    UBattle Battle = Start();
    EXPECT_EQ(Battle.Attack(First, Second), EActionResult::Done);
    EXPECT_LT(Battle.Find(First)->MovesLeft, 4);

    const std::vector<FBattleEvent> Events = Battle.TakeEvents();
    ASSERT_EQ(Events.size(), 1u);
    const FUnitAttacked * Attacked = std::get_if<FUnitAttacked>(&Events[0]);
    ASSERT_NE(Attacked, nullptr);
    EXPECT_FALSE(Attacked->Outcome.bWasShot);
    EXPECT_EQ(Attacked->Attacker, *Battle.Find(First));
    EXPECT_EQ(Attacked->Defender, *Battle.Find(Second));
    EXPECT_GT(Attacked->Outcome.Damage.Defender.GetTotal(), 0);
    EXPECT_LT(Attacked->Defender.Figures, 6);
    EXPECT_TRUE(Battle.TakeEvents().empty());
}


TEST_F(FBattleTest, ShootsFromAfar)
{
    Add(Bowman, Merlin, 3, 4);
    Add(Soldier, Raven, 7, 4);
    UBattle Battle = Start();
    EXPECT_EQ(Battle.Attack(First, Second), EActionResult::Done);
    EXPECT_EQ(Battle.Find(First)->Ammo, 7);
    const std::vector<FBattleEvent> Events = Battle.TakeEvents();
    ASSERT_EQ(Events.size(), 1u);
    EXPECT_TRUE(std::get<FUnitAttacked>(Events[0]).Outcome.bWasShot);
}


TEST_F(FBattleTest, RefusesImpossibleAttacks)
{
    Add(Soldier, Merlin, 3, 4);
    Add(Soldier, Raven, 7, 4);          // too far to strike
    Add(Soldier, Merlin, 3, 5);         // a friend
    Add(Soldier, Merlin, 6, 4, 0);      // no moves left
    UBattle Battle = Start();
    const uint32_t Before = Random.GetState();
    EXPECT_EQ(Battle.Attack(First, Second), EActionResult::NotPossible);
    EXPECT_EQ(Battle.Attack(First, FBattleUnitId(3)), EActionResult::NotPossible);
    EXPECT_EQ(Battle.Attack(First, First), EActionResult::NotPossible);
    EXPECT_EQ(Battle.Attack(FBattleUnitId(4), Second), EActionResult::NotPossible);
    EXPECT_EQ(Battle.Attack(First, FBattleUnitId(9)), EActionResult::NotPossible);
    EXPECT_EQ(Battle.Attack(FBattleUnitId(), Second), EActionResult::NotPossible);
    EXPECT_EQ(Random.GetState(), Before);
    EXPECT_TRUE(Battle.TakeEvents().empty());
}


TEST_F(FBattleTest, TheDeadStayButDoNothing)
{
    Add(Soldier, Merlin, 3, 4, 100);
    Add(Bowman, Raven, 4, 4);
    UBattle Battle = Start();
    for(int Count = 0; (Count < 40) && (Battle.Find(Second)->State == EBattleUnitState::Active); Count++)
    {
        ASSERT_EQ(Battle.Attack(First, Second), EActionResult::Done);
    }
    ASSERT_NE(Battle.Find(Second)->State, EBattleUnitState::Active);
    EXPECT_EQ(Battle.GetUnits().size(), 2u);
    EXPECT_EQ(Battle.Attack(First, Second), EActionResult::NotPossible);
    EXPECT_EQ(Battle.Attack(Second, First), EActionResult::NotPossible);
}


TEST_F(FBattleTest, OnlyWallCrushersOfTheAttackerBreakWalls)
{
    const FBattleSquare Wall{BattleTownX, BattleTownY};
    Setup.Field.bIsTown = true;
    Setup.Field.bHasWalls = true;
    Setup.Field.Walls[0][0] = EWallState::Intact;
    Add(Catapult, Merlin, BattleTownX - 1, BattleTownY, 100);
    Add(Soldier, Merlin, BattleTownX - 1, BattleTownY + 1);
    Add(Catapult, Raven, BattleTownX + 1, BattleTownY);
    UBattle Battle = Start();
    EXPECT_EQ(Battle.AttackWall(Second, Wall), EActionResult::NotPossible);
    EXPECT_EQ(Battle.AttackWall(FBattleUnitId(3), Wall), EActionResult::NotPossible);
    EXPECT_EQ(Battle.AttackWall(First, FBattleSquare{BattleTownX + 1, BattleTownY}), EActionResult::NotPossible);

    int AttackCount = 0;
    while((AttackCount < 40) && (Battle.GetField().Walls[0][0] == EWallState::Intact))
    {
        ASSERT_EQ(Battle.AttackWall(First, Wall), EActionResult::Done);
        AttackCount++;
    }
    EXPECT_EQ(Battle.GetField().Walls[0][0], EWallState::Broken);
    EXPECT_EQ(Battle.AttackWall(First, Wall), EActionResult::NotPossible);
    const std::vector<FBattleEvent> Events = Battle.TakeEvents();
    ASSERT_EQ(Events.size(), static_cast<size_t>(AttackCount));
    EXPECT_TRUE(std::get<FWallAttacked>(Events.back()).bBroke);
}


TEST_F(FBattleTest, SameDiceSameBattle)
{
    Add(Soldier, Merlin, 3, 4, 100);
    Add(Soldier, Raven, 4, 4, 100);
    std::vector<std::vector<FBattleUnit>> Results;
    for(int Run = 0; Run < 2; Run++)
    {
        Random.SetState(99);
        UBattle Battle = Start();
        for(int Count = 0; Count < 3; Count++)
        {
            Battle.Attack(First, Second);
            Battle.Attack(Second, First);
        }
        Results.emplace_back(Battle.GetUnits().begin(), Battle.GetUnits().end());
    }
    EXPECT_EQ(Results[0], Results[1]);
}


TEST_F(FBattleTest, TheSubsystemHoldsSeveralBattles)
{
    Add(Soldier, Merlin, 3, 4);
    Add(Soldier, Raven, 4, 4);
    UBattleSubsystem Battles(UnitTypes, Spells, Random, nullptr);
    UBattle & One = Battles.Start(Setup);
    UBattle & Other = Battles.Start(Setup);
    EXPECT_EQ(One.Attack(First, Second), EActionResult::Done);
    EXPECT_TRUE(Other.TakeEvents().empty());
    Battles.End(One);
    EXPECT_EQ(Other.Attack(First, Second), EActionResult::Done);
}
