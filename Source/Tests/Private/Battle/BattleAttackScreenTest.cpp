// Whole attacks against Battle_Unit_Attack(), which draws them, so on the real battle screen. That is slow, about 0.1 seconds for each picture.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iterator>
#include <memory>
#include <optional>

#include <gtest/gtest.h>

#include "AttackRules.h"
#include "BattleValues.h"
#include "DamageRules.h"
#include "OldGameBridge.h"
#include "RandomGenerator.h"

#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "STU_GARB.h"
#include "random.h"

#include "Combat.h"
#include "LOADER.h"

#include "BattleText.h"
#include "RandomOldBattle.h"
#include "Support/OldGame.h"

using BattleFakes::DescribeDifference;

namespace
{

constexpr int16_t WallTarget = 99;


class FBattleAttackScreenTest : public testing::Test
{
protected:
    void SetUp() override
    {
        SKIP_WITHOUT_OLD_GAME();
        FOldGame::StartNewWorld(4711);
        UnitTypes = OldGameBridge::MakeUnitTypeTable();
        Spells = OldGameBridge::MakeSpellTable();
        for(auto & Hero : _players[NEUTRAL_PLAYER_IDX].Heroes)
        {
            std::fill(std::begin(Hero.Items), std::end(Hero.Items), static_cast<int16_t>(ST_UNDEFINED));
        }
        LoadScreen();
    }

    // As Combat_Screen() does. The field and one unit are kept, because every random battle needs their pictures.
    void LoadScreen()
    {
        _combat_wx = _FORTRESSES[1].wx;
        _combat_wy = _FORTRESSES[1].wy;
        _combat_wp = _FORTRESSES[1].wp;
        _combat_attacker_player = 0;
        _combat_defender_player = 1;
        Allocate_Combat_Base_Blocks();
        Combat_Screen_Load_Resources();
        Cache_Graphics_Combat();
        Build_Battlefield(_combat_wx, _combat_wy, _combat_wp);
        int16_t Troops[] = {0};
        Prepare_All_Battle_Units(1, Troops);
        Combat_Cache_Write();
        PictureOfUnit = battle_units[0].bufpi;
        FieldWithPictures = *battlefield;
        _auto_combat_flag = ST_TRUE;        // no messages
    }

    // Units with no figures, or with more than they can have, can not be drawn.
    void StartRandomBattle()
    {
        const auto CanBeDrawn = [](const s_BATTLE_UNIT & Unit) { return (Unit.figure_cnt > 0) && (Unit.figure_cnt <= Unit.figure_max); };
        do
        {
            StartAnyBattle();
        }
        while(!CanBeDrawn(battle_units[0]) || !CanBeDrawn(battle_units[1]));
    }

    // Unit 0 can crush it, unless it is on the wrong side.
    void PutUnit1BehindWall()
    {
        s_BATTLE_UNIT & First = battle_units[0];
        s_BATTLE_UNIT & Second = battle_units[1];
        Second.cgx = BattleTownX + BattleTownSize - 1;
        Second.cgy = static_cast<int16_t>(BattleTownY + Battle.Below(BattleTownSize));
        First.cgx = static_cast<int16_t>(Second.cgx + (Battle.OneIn(2) ? 1 : Battle.From(1, 8)));
        First.cgy = Second.cgy;
        battlefield->walls[Second.cgy - BattleTownY][Second.cgx - BattleTownX] = static_cast<int16_t>(Battle.OneIn(8) ? 2 : 1);
        First.Abilities |= UA_WALLCRUSHER;
        First.controller_idx = static_cast<int8_t>(Battle.OneIn(8) ? Battle.GetDefender() : Battle.GetAttacker());
    }

    void StartAnyBattle()
    {
        Battle.Start();
        const s_BATTLEFIELD Random = *battlefield;
        *battlefield = FieldWithPictures;
        battlefield->walled = ST_TRUE;
        std::copy(&Random.walls[0][0], &Random.walls[0][0] + (BattleTownSize * BattleTownSize), &battlefield->walls[0][0]);
        battlefield->wall_of_fire = Random.wall_of_fire;
        battlefield->wall_of_darkness = Random.wall_of_darkness;
        for(int Count = 0; Count < UnitCount; Count++)
        {
            const int Index = Battle.AddAny();
            Battle.RandomizeBattleUnit(Index);
            Battle.RandomizeSpecials(Index);
        }
        Set_Stack_Garbage_Seed(1);
        FOldBattle::Update();
        for(int Index = 0; Index < UnitCount; Index++)
        {
            battle_units[Index].bufpi = PictureOfUnit;
            battle_units[Index].movement_points = static_cast<int8_t>(Battle.Below(30));
            Battle.RandomizeStrength(Index);
        }
        Battle.RandomizeSquares(0, 1);
    }

    // Original bug: the blood of each unit is rolled with the generator of the rules.
    void SkipDrawingRolls(int BleedingUnitCount)
    {
        for(int Count = 0; Count < BleedingUnitCount * 20; Count++)
        {
            Generator.Roll(4);
        }
    }

    // Unit 0 attacks unit 1.
    void AttackStepByStep(FBattleState & State, std::optional<bool> bShoots, bool bIsDrawn)
    {
        if(!bShoots)
        {
            return;
        }
        const FBattleSquare Square = State.Units[1].Square;
        State.Units[0].Target = Square;
        const FAttackResult Result = AttackRules::Roll(State, 0, 1, *bShoots, Tables, Generator);
        State.Units[1].AttackCount++;
        if(!*bShoots)
        {
            State.Units[1].Target = State.Units[0].Square;
        }
        SkipDrawingRolls(bIsDrawn ? (*bShoots ? 1 : 2) : 0);
        AttackRules::Pay(State, 0, *bShoots, Tables);
        DamageRules::Apply(State.Units[1], Result.Defender);
        DamageRules::Apply(State.Units[0], Result.Attacker);
        AttackRules::RollWallDamage(State, 0, Square, Generator);
    }

    static constexpr int UnitCount = 4;

    FUnitTypeTable UnitTypes;
    FSpellTable Spells;
    FRandom Generator;
    const FBattleTables Tables{UnitTypes, Spells};
    BattleFakes::FRandomOldBattle Battle{31415};
    int16_t PictureOfUnit = 0;
    s_BATTLEFIELD FieldWithPictures;
};

} // namespace


// Also shows how a battle that is drawn does the steps of Attack() one by one.
TEST_F(FBattleAttackScreenTest, UnitsAttackUnits)
{
    int ShotCount = 0;
    int StrikeCount = 0;
    int NothingCount = 0;
    int BrokenWallCount = 0;
    int DeadCount = 0;
    for(int Count = 0; Count < 100; Count++)
    {
        StartRandomBattle();
        if(Battle.OneIn(2))
        {
            PutUnit1BehindWall();
        }
        const FBattleState Before = OldGameBridge::ReadBattle();
        const uint32_t Seed = Get_Random_Seed();
        const std::optional<bool> bShoots = AttackRules::ChoosesToShoot(Before, 0, 1);

        FBattleState New = Before;
        Generator.SetState(Seed);
        AttackStepByStep(New, bShoots, true);
        Battle_Unit_Attack(0, 1, 0, 0);
        ASSERT_EQ(DescribeDifference(New, OldGameBridge::ReadBattle()), "") << "attack " << Count;
        ASSERT_EQ(Generator.GetState(), Get_Random_Seed()) << "attack " << Count;

        FBattleState NotDrawn = Before;
        Generator.SetState(Seed);
        AttackStepByStep(NotDrawn, bShoots, false);
        const uint32_t SeedAfterSteps = Generator.GetState();
        FBattleState AtOnce = Before;
        Generator.SetState(Seed);
        AttackRules::Attack(AtOnce, 0, 1, Tables, Generator);
        ASSERT_EQ(DescribeDifference(AtOnce, NotDrawn), "") << "attack " << Count;
        ASSERT_EQ(Generator.GetState(), SeedAfterSteps) << "attack " << Count;

        ShotCount += (bShoots && *bShoots) ? 1 : 0;
        StrikeCount += (bShoots && !*bShoots) ? 1 : 0;
        NothingCount += bShoots ? 0 : 1;
        BrokenWallCount += (New.Field == Before.Field) ? 0 : 1;
        DeadCount += (New.Units[1].State != EBattleUnitState::Active) ? 1 : 0;
    }
    EXPECT_GT(ShotCount, 20);
    EXPECT_GT(StrikeCount, 10);
    EXPECT_GT(NothingCount, 3);
    EXPECT_GT(BrokenWallCount, 5);
    EXPECT_GT(DeadCount, 10);
}


TEST_F(FBattleAttackScreenTest, UnitsAttackWalls)
{
    int NearCount = 0;
    int FarCount = 0;
    int BrokenWallCount = 0;
    for(int Count = 0; Count < 100; Count++)
    {
        StartRandomBattle();
        if(!Battle.OneIn(5))
        {
            PutUnit1BehindWall();
        }
        FBattleState New = OldGameBridge::ReadBattle();
        const FBattleState Before = New;
        const FBattleSquare Square = New.Units[1].Square;
        const uint32_t StateBefore = Get_Random_Seed();
        Generator.SetState(StateBefore);
        AttackRules::AttackWall(New, 0, Square, Tables, Generator);
        Battle_Unit_Attack(0, WallTarget, Square.X, Square.Y);
        ASSERT_EQ(DescribeDifference(New, OldGameBridge::ReadBattle()), "") << "attack " << Count;

        const bool bIsNear = (std::abs(New.Units[0].Square.X - Square.X) <= 1) && (std::abs(New.Units[0].Square.Y - Square.Y) <= 1);
        const bool bAttacks = (Generator.GetState() != StateBefore);
        SkipDrawingRolls((bAttacks && bIsNear) ? 1 : 0);
        ASSERT_EQ(Generator.GetState(), Get_Random_Seed()) << "attack " << Count;
        NearCount += (bAttacks && bIsNear) ? 1 : 0;
        FarCount += (bAttacks && !bIsNear) ? 1 : 0;
        BrokenWallCount += (New.Field == Before.Field) ? 0 : 1;
    }
    EXPECT_GT(NearCount, 10);
    EXPECT_GT(FarCount, 10);
    EXPECT_GT(BrokenWallCount, 5);
}
