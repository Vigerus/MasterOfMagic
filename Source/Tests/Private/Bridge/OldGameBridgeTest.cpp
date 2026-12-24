#include <cstddef>
#include <cstring>
#include <memory>
#include <vector>

#include <gtest/gtest.h>

#include "OldGameBridge.h"
#include "OldGameLairs.h"

#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "MOX_DEF.h"
#include "random.h"

#include "CITYCALC.h"
#include "Combat.h"
#include "NEXTTURN.h"
#include "UNITTYPE.h"

#include "Support/OldGame.h"

// The bridge must not change anything on the way, or a comparison of old and new code means nothing.
class FOldGameBridgeTest : public testing::Test
{
protected:
    static void Start(int TurnCount)
    {
        FOldGame::StartNewWorld(777);
        for(int Turn = 0; Turn < TurnCount; Turn++)
        {
            FOldGame::PlayTurn();
        }
    }
};


TEST_F(FOldGameBridgeTest, KeepsTheLairs)
{
    SKIP_WITHOUT_OLD_GAME();
    Start(40);

    const std::vector<FLair> Lairs = OldGameBridge::ReadLairs();
    ASSERT_EQ(Lairs.size(), static_cast<size_t>(NUM_LAIRS));
    OldGameBridge::WriteLairs(Lairs);
    EXPECT_EQ(OldGameBridge::ReadLairs(), Lairs);

    // Also through the new module.
    const std::unique_ptr<IWizards> Wizards = OldGameBridge::CreateWizards();
    const std::unique_ptr<IUnits> Units = OldGameBridge::CreateUnits();
    const std::unique_ptr<IItems> Items = OldGameBridge::CreateItems();
    const std::unique_ptr<ISpells> Spells = OldGameBridge::CreateSpells();
    const std::unique_ptr<IBattles> Battles = OldGameBridge::CreateBattles();
    const std::unique_ptr<IRandom> OldRandom = OldGameBridge::CreateRandom();
    const FUnitTypeTable UnitTypes = OldGameBridge::MakeUnitTypeTable();
    FIdGenerator Ids;
    FGameEvents Events;
    const std::unique_ptr<ILairs> NewLairs = CreateLairs(UnitTypes, *Wizards, *Units, *Items, *Spells, *Battles, *OldRandom, Ids, Events, Lairs);

    int IntactCount = 0;
    for(const EPlane Plane : {EPlane::Arcanus, EPlane::Myrror})
    {
        for(size_t Index = 0; Index < WORLD_SIZE; Index++)
        {
            const FMapSquare Square = FMapSquare::FromIndex(Index);
            const int16_t Slot = OldGameBridge::FindLairSlot(Square.X, Square.Y, static_cast<int>(Plane));
            const std::optional<FLairId> Found = NewLairs->FindAt(FMapPosition{Square, Plane});
            ASSERT_EQ(Found.has_value(), Slot != ST_UNDEFINED);
            if(Found)
            {
                IntactCount++;
                EXPECT_EQ(Found->GetValue(), static_cast<uint32_t>(Slot + 1));
            }
        }
    }
    EXPECT_GT(IntactCount, 50);
}


TEST_F(FOldGameBridgeTest, KeepsTheWizards)
{
    SKIP_WITHOUT_OLD_GAME();
    Start(40);

    std::vector<char> Before(sizeof(_players));
    std::memcpy(Before.data(), _players, sizeof(_players));
    const std::vector<FWizard> Wizards = OldGameBridge::ReadWizards();
    ASSERT_EQ(Wizards.size(), static_cast<size_t>(_num_players));
    OldGameBridge::WriteWizards(Wizards);
    EXPECT_EQ(std::memcmp(Before.data(), _players, sizeof(_players)), 0);
}


// The game makes its table before the old code has calculated the upkeep.
TEST_F(FOldGameBridgeTest, KnowsTheUpkeepOfUnitTypesAtAnyTime)
{
    SKIP_WITHOUT_OLD_GAME();
    Start(0);

    std::vector<int> Expected;
    for(s_UNIT_TYPE & Type : _unit_type_table)
    {
        Expected.push_back(Type.Upkeep);
        Type.Upkeep = 77;
    }
    const FUnitTypeTable UnitTypes = OldGameBridge::MakeUnitTypeTable();
    ASSERT_EQ(UnitTypes.size(), Expected.size());
    for(size_t Type = 0; Type < Expected.size(); Type++)
    {
        EXPECT_EQ(UnitTypes[Type].Upkeep, Expected[Type]) << "type " << Type;
        EXPECT_EQ(_unit_type_table[Type].Upkeep, 77);
    }
}


TEST_F(FOldGameBridgeTest, CountsWhatTheOldCodeCounts)
{
    SKIP_WITHOUT_OLD_GAME();
    Start(60);

    const std::unique_ptr<IUnits> Units = OldGameBridge::CreateUnits();
    for(int16_t Player = 0; Player < _num_players; Player++)
    {
        const FArmyTotals Army = Units->GetTotals(OldGameBridge::ToWizardId(Player));
        EXPECT_EQ(std::max(Army.GoldUpkeep - Player_Fame(Player), 0), Player_Armies_Gold_Upkeep(Player));
        EXPECT_EQ(Army.NormalUnits, Player_Armies_Food_Upkeep(Player));
        EXPECT_GT(Army.NormalUnits, 0);
    }
}


// A battle through the bridge is the battle of the old code. This is also how old and new code are compared: take a snapshot of the world,
// run the old code, keep the result, restore the snapshot, run the new code.
TEST_F(FOldGameBridgeTest, FightsAsTheOldCode)
{
    SKIP_WITHOUT_OLD_GAME();
    Start(1);

    constexpr int16_t Player = 1;
    int WonCount = 0;
    int LostCount = 0;
    for(int16_t Slot = 0; Slot < NUM_LAIRS; Slot++)
    {
        const FLair Lair = OldGameBridge::ReadLairs()[static_cast<size_t>(Slot)];
        if(!Lair.bIsIntact || (Lair.Guards[0].Count == 0))
        {
            continue;
        }
        const int16_t X = Lair.Position.Square.X;
        const int16_t Y = Lair.Position.Square.Y;
        const int16_t Plane = static_cast<int16_t>(Lair.Position.Plane);

        FOldGame::TakeSnapshot();
        for(int Count = 0; Count < 4; Count++)
        {
            Create_Unit(static_cast<int16_t>(ToIndex((Slot % 2 == 0) ? EUnitType::GreatDrake : EUnitType::Sprites)), Player, X, Y, Plane, 2000);
        }
        const uint32_t StartRandom = Get_Random_Seed();
        _combat_environ = cnv_Lair;
        _combat_environ_idx = Slot;
        _combat_wx = X;
        _combat_wy = Y;
        _combat_wp = Plane;
        const bool bOldWon = (Lair_Combat_Do(Slot, Player) == ST_TRUE);
        const std::vector<FLair> OldLairs = OldGameBridge::ReadLairs();
        const uint32_t OldRandom = Get_Random_Seed();
        const int16_t OldUnitCount = _units;

        FOldGame::RestoreSnapshot();
        for(int Count = 0; Count < 4; Count++)
        {
            Create_Unit(static_cast<int16_t>(ToIndex((Slot % 2 == 0) ? EUnitType::GreatDrake : EUnitType::Sprites)), Player, X, Y, Plane, 2000);
        }
        ASSERT_EQ(Get_Random_Seed(), StartRandom);
        const FMonsterBattleResult Result = OldGameBridge::CreateBattles()->FightMonsters(OldGameBridge::ToWizardId(Player), Lair.Position,
            {{Lair.Guards[0].Type, Lair.Guards[0].Count}, {Lair.Guards[1].Type, Lair.Guards[1].Count}});

        EXPECT_EQ(Result.bWizardWon, bOldWon);
        EXPECT_EQ(Result.Survivors.empty(), bOldWon);
        EXPECT_EQ(OldGameBridge::ReadLairs(), OldLairs);
        EXPECT_EQ(Get_Random_Seed(), OldRandom);
        EXPECT_EQ(_units, OldUnitCount);
        (bOldWon ? WonCount : LostCount)++;

        FOldGame::RestoreSnapshot();
    }
    EXPECT_GT(WonCount, 10);
    EXPECT_GT(LostCount, 10);
}
