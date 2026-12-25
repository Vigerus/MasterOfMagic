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
constexpr EUnitType Ship = EUnitType::Galley;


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
        SetType(Ship, 5);
        UnitTypes[static_cast<size_t>(ToIndex(Ship))].Moves = 0;
        UnitTypes[static_cast<size_t>(ToIndex(Catapult))].Abilities = UA_WALLCRUSHER;
        Setup.Sides[0].Wizard = Merlin;
        Setup.Sides[1].Wizard = Raven;
        Setup.Field.Terrain.Ground.fill(2);
        Setup.Field.Terrain.Air.fill(2);
        Setup.Field.Terrain.Water.fill(255);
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

    void Add(EUnitType Type, FWizardId Owner, int X, int Y)
    {
        FBattleParticipant Participant;
        Participant.Unit.Type = Type;
        Participant.Unit.Owner = Owner;
        Participant.Square = {static_cast<int16_t>(X), static_cast<int16_t>(Y)};
        Setup.Units.push_back(Participant);
    }

    FUnitTypeInfo & GetInfo(EUnitType Type) { return UnitTypes[static_cast<size_t>(ToIndex(Type))]; }

    // The defender begins.
    UBattle Start() { return UBattle(Setup, UnitTypes, Spells, Random); }

    static void LetAttackerBegin(UBattle & Battle)
    {
        ASSERT_EQ(Battle.EndTurn(EBattleSide::Defender), EActionResult::Done);
        Battle.TakeEvents();
    }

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
    GetInfo(Soldier).Hits = 4;          // both survive
    Add(Soldier, Merlin, 3, 4);
    Add(Soldier, Raven, 4, 4);
    UBattle Battle = Start();
    LetAttackerBegin(Battle);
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
    LetAttackerBegin(Battle);
    EXPECT_EQ(Battle.Attack(First, Second), EActionResult::Done);
    EXPECT_EQ(Battle.Find(First)->Ammo, 7);
    const std::vector<FBattleEvent> Events = Battle.TakeEvents();
    ASSERT_FALSE(Events.empty());
    EXPECT_TRUE(std::get<FUnitAttacked>(Events[0]).Outcome.bWasShot);
}


TEST_F(FBattleTest, RefusesImpossibleAttacks)
{
    Add(Soldier, Merlin, 3, 4);
    Add(Soldier, Raven, 7, 4);          // too far to strike
    Add(Soldier, Merlin, 3, 5);         // a friend
    Add(Ship, Merlin, 6, 4);            // no moves
    UBattle Battle = Start();
    LetAttackerBegin(Battle);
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
    Add(Soldier, Merlin, 3, 4);
    Add(Bowman, Raven, 4, 4);
    UBattle Battle = Start();
    LetAttackerBegin(Battle);
    for(int Count = 0; (Count < 40) && (Battle.Find(Second)->State == EBattleUnitState::Active); Count++)
    {
        if(Battle.Attack(First, Second) != EActionResult::Done)
        {
            ASSERT_EQ(Battle.EndTurn(EBattleSide::Attacker), EActionResult::Done);
            ASSERT_EQ(Battle.EndTurn(EBattleSide::Defender), EActionResult::Done);
        }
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
    Add(Catapult, Merlin, BattleTownX - 1, BattleTownY);
    Add(Soldier, Merlin, BattleTownX - 1, BattleTownY + 1);
    Add(Catapult, Raven, BattleTownX + 1, BattleTownY);
    UBattle Battle = Start();
    LetAttackerBegin(Battle);
    EXPECT_EQ(Battle.AttackWall(Second, Wall), EActionResult::NotPossible);
    EXPECT_EQ(Battle.AttackWall(FBattleUnitId(3), Wall), EActionResult::NotYourTurn);
    EXPECT_EQ(Battle.AttackWall(First, FBattleSquare{BattleTownX + 1, BattleTownY}), EActionResult::NotPossible);

    int AttackCount = 0;
    while((AttackCount < 40) && (Battle.GetField().Walls[0][0] == EWallState::Intact))
    {
        if(Battle.AttackWall(First, Wall) == EActionResult::Done)
        {
            AttackCount++;
            continue;
        }
        ASSERT_EQ(Battle.EndTurn(EBattleSide::Attacker), EActionResult::Done);
        ASSERT_EQ(Battle.EndTurn(EBattleSide::Defender), EActionResult::Done);
    }
    EXPECT_EQ(Battle.GetField().Walls[0][0], EWallState::Broken);
    EXPECT_EQ(Battle.AttackWall(First, Wall), EActionResult::NotPossible);
    const std::vector<FBattleEvent> Events = Battle.TakeEvents();
    EXPECT_EQ(std::count_if(Events.begin(), Events.end(), [](const FBattleEvent & Event) { return std::holds_alternative<FWallAttacked>(Event); }), AttackCount);
    EXPECT_TRUE(std::get<FWallAttacked>(Events.back()).bBroke);
}


TEST_F(FBattleTest, SameDiceSameBattle)
{
    Add(Soldier, Merlin, 3, 4);
    Add(Soldier, Raven, 4, 4);
    std::vector<std::vector<FBattleUnit>> Results;
    for(int Run = 0; Run < 2; Run++)
    {
        Random.SetState(99);
        UBattle Battle = Start();
    LetAttackerBegin(Battle);
        for(int Count = 0; Count < 3; Count++)
        {
            Battle.Attack(First, Second);
            Battle.EndTurn(EBattleSide::Attacker);
            Battle.Attack(Second, First);
            Battle.EndTurn(EBattleSide::Defender);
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
    LetAttackerBegin(One);
    LetAttackerBegin(Other);
    EXPECT_EQ(One.Attack(First, Second), EActionResult::Done);
    EXPECT_TRUE(Other.TakeEvents().empty());
    Battles.End(One);
    EXPECT_EQ(Other.Attack(First, Second), EActionResult::Done);
}


TEST_F(FBattleTest, SidesTakeTurnsAndTheDefenderBegins)
{
    Add(Soldier, Merlin, 3, 4);
    Add(Soldier, Raven, 4, 4);
    UBattle Battle = Start();
    EXPECT_EQ(Battle.GetRound(), 1);
    EXPECT_EQ(Battle.GetActiveSide(), EBattleSide::Defender);
    EXPECT_EQ(Battle.Attack(First, Second), EActionResult::NotYourTurn);
    EXPECT_EQ(Battle.Move(First, {2, 4}), EActionResult::NotYourTurn);
    EXPECT_EQ(Battle.EndTurn(EBattleSide::Attacker), EActionResult::NotYourTurn);
    EXPECT_EQ(Battle.Flee(EBattleSide::Attacker), EActionResult::NotYourTurn);
    EXPECT_EQ(Battle.EndTurn(EBattleSide::Defender), EActionResult::Done);
    EXPECT_EQ(Battle.GetActiveSide(), EBattleSide::Attacker);
    EXPECT_EQ(Battle.Move(First, {2, 4}), EActionResult::Done);
    EXPECT_EQ(Battle.Find(First)->MovesLeft, 2);
    EXPECT_EQ(Battle.EndTurn(EBattleSide::Attacker), EActionResult::Done);
    EXPECT_EQ(Battle.GetRound(), 2);
    EXPECT_EQ(Battle.GetActiveSide(), EBattleSide::Defender);
    EXPECT_EQ(Battle.Find(First)->MovesLeft, 4);
}


TEST_F(FBattleTest, MovesOnlyWhereItCan)
{
    Add(Soldier, Merlin, 3, 4);
    Add(Soldier, Raven, 5, 4);
    Setup.Field.Terrain.Ground[FBattleSquare{3, 5}.ToIndex()] = 255;
    UBattle Battle = Start();
    LetAttackerBegin(Battle);
    EXPECT_EQ(Battle.Move(First, {3, 5}), EActionResult::NotPossible);      // no ground
    EXPECT_EQ(Battle.Move(First, {5, 4}), EActionResult::NotPossible);      // somebody is there
    EXPECT_EQ(Battle.Move(First, {3, 4}), EActionResult::NotPossible);      // it is there
    EXPECT_EQ(Battle.Move(First, {9, 4}), EActionResult::NotPossible);      // too far
    EXPECT_EQ(Battle.Move(First, {-1, 4}), EActionResult::NotPossible);
    EXPECT_TRUE(Battle.TakeEvents().empty());

    EXPECT_EQ(Battle.Move(First, {3, 2}), EActionResult::Done);
    const std::vector<FBattleEvent> Events = Battle.TakeEvents();
    ASSERT_EQ(Events.size(), 1u);
    const FUnitMoved & Moved = std::get<FUnitMoved>(Events[0]);
    EXPECT_EQ(Moved.Path, (std::vector<FBattleSquare>{{3, 3}, {3, 2}}));
    EXPECT_EQ(Moved.Unit, *Battle.Find(First));
    EXPECT_FALSE(Moved.bTeleported);
    EXPECT_EQ(Battle.Find(First)->MovesLeft, 0);
    EXPECT_EQ(Battle.Move(First, {3, 1}), EActionResult::NotPossible);
}


// As in the original
TEST_F(FBattleTest, TheDefenderWinsWhenNobodyIsLeft)
{
    GetInfo(Soldier).Melee = 100;
    Add(Soldier, Merlin, 3, 4);
    Add(Soldier, Raven, 4, 4);
    UBattle Battle = Start();
    LetAttackerBegin(Battle);
    EXPECT_EQ(Battle.Attack(First, Second), EActionResult::Done);
    EXPECT_NE(Battle.Find(First)->State, EBattleUnitState::Active);
    EXPECT_NE(Battle.Find(Second)->State, EBattleUnitState::Active);
    EXPECT_EQ(Battle.GetResult(), std::optional(FBattleResult{EBattleSide::Defender, EBattleEnd::Destroyed}));
}


TEST_F(FBattleTest, WhoFleesLoses)
{
    Add(Soldier, Merlin, 3, 4);
    Add(Soldier, Raven, 5, 4);
    UBattle Battle = Start();
    EXPECT_FALSE(Battle.GetResult().has_value());
    EXPECT_EQ(Battle.Flee(EBattleSide::Defender), EActionResult::Done);
    const FBattleResult Expected{EBattleSide::Attacker, EBattleEnd::Fled};
    EXPECT_EQ(Battle.GetResult(), std::optional(Expected));
    EXPECT_EQ(Battle.Find(Second)->State, EBattleUnitState::Fleeing);
    EXPECT_EQ(std::get<FBattleResult>(Battle.TakeEvents().back()), Expected);
    EXPECT_EQ(Battle.EndTurn(EBattleSide::Defender), EActionResult::NotPossible);
    EXPECT_EQ(Battle.Move(First, {3, 3}), EActionResult::NotPossible);
}


TEST_F(FBattleTest, TheDefenderWinsAfterFiftyRounds)
{
    Add(Soldier, Merlin, 3, 4);
    Add(Soldier, Raven, 9, 4);
    UBattle Battle = Start();
    for(int Round = 1; Round <= 50; Round++)
    {
        ASSERT_EQ(Battle.GetRound(), Round);
        ASSERT_FALSE(Battle.GetResult().has_value());
        ASSERT_EQ(Battle.EndTurn(EBattleSide::Defender), EActionResult::Done);
        ASSERT_EQ(Battle.EndTurn(EBattleSide::Attacker), EActionResult::Done);
    }
    EXPECT_EQ(Battle.GetResult(), std::optional(FBattleResult{EBattleSide::Defender, EBattleEnd::TooManyRounds}));
}


// In the old code it hits twice before the first turn of a person who attacks a computer player.
TEST_F(FBattleTest, WrackHitsOnceAtTheStartOfARound)
{
    GetInfo(Soldier).Resistance = -10;      // each figure fails
    GetInfo(Soldier).Figures = 2;
    GetInfo(Soldier).Hits = 20;
    Setup.Sides[1].Enchantments[static_cast<size_t>(EBattleEnchantment::Wrack)] = 1;
    Add(Soldier, Merlin, 3, 4);
    Add(Soldier, Raven, 9, 4);
    UBattle Battle = Start();
    EXPECT_EQ(Battle.Find(First)->Damage.Normal, 4);         // twice the damage of both figures
    EXPECT_EQ(Battle.Find(Second)->Damage.Normal, 0);
    LetAttackerBegin(Battle);
    EXPECT_EQ(Battle.Find(First)->Damage.Normal, 4);
    Battle.EndTurn(EBattleSide::Attacker);
    EXPECT_EQ(Battle.Find(First)->Damage.Normal, 8);
}


TEST_F(FBattleTest, LightningHitsOnlyEnemies)
{
    Spells[static_cast<size_t>(ToIndex(ESpell::WallOfStone))].Strength = 30;
    GetInfo(Soldier).Hits = 40;
    Setup.Sides[0].Enchantments[static_cast<size_t>(EBattleEnchantment::CallLightning)] = 1;
    Add(Soldier, Merlin, 3, 4);
    Add(Soldier, Raven, 9, 4);
    UBattle Battle = Start();
    EXPECT_EQ(Battle.Find(First)->Damage.Normal, 0);
    const std::vector<FBattleEvent> Events = Battle.TakeEvents();
    const auto HitCount = std::count_if(Events.begin(), Events.end(), [](const FBattleEvent & Event) { return std::holds_alternative<FUnitHitBySpell>(Event); });
    EXPECT_GE(HitCount, 3);
    EXPECT_LE(HitCount, 5);
    EXPECT_GT(Battle.Find(Second)->Damage.Normal, 0);
}
