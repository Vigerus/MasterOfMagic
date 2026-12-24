#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>

#include <gtest/gtest.h>

#include "OldGamePathfinding.h"

#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "MovePath.h"

#include "Combat.h"
#include "Support/OldGame.h"

extern int16_t movement_path_grid_cell_count;

namespace
{

struct FBattleBuffers
{
    std::array<uint8_t, 504> PathCosts{};
    alignas(int16_t) std::array<uint8_t, 504> MoveCosts{};
    std::array<int16_t, 30> X{};
    std::array<int16_t, 30> Y{};

    FBattleBuffers()
    {
        MoveCosts.fill(2);
        _cmbt_mvpth_c = PathCosts.data();
        _cmbt_movepath_cost_map = MoveCosts.data();
        _cmbt_mvpth_x = X.data();
        _cmbt_mvpth_y = Y.data();
    }
    FBattleBuffers(const FBattleBuffers &) = delete;
    FBattleBuffers & operator=(const FBattleBuffers &) = delete;

    ~FBattleBuffers()
    {
        _cmbt_mvpth_c = nullptr;
        _cmbt_movepath_cost_map = nullptr;
        _cmbt_mvpth_x = nullptr;
        _cmbt_mvpth_y = nullptr;
    }
};

} // namespace


// Original bug, kept: a stack of swimming foresters makes sea impassable for all swimmers.
TEST(FOldGamePathfinding, SwimmingForestersDamageTheMapForSwimmers)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(12345);

    s_MOVE_MODE_COST_MAPS & Maps = movement_mode_cost_maps[ARCANUS_PLANE];
    const s_MOVE_MODE_COST_MAPS Before = Maps;
    FMoveAbilities Abilities;
    Abilities.bSwimming = true;
    Abilities.bForester = true;
    const FMapMoveCosts Costs = OldGameBridge::CombineMoveCosts(EPlane::Arcanus, Abilities);

    EXPECT_EQ(std::memcmp(Costs.data(), Before.forester.moves2, WORLD_SIZE), 0);
    int Blocked = 0;
    for(size_t Index = 0; Index < WORLD_SIZE; Index++)
    {
        EXPECT_EQ(Maps.swimming.moves2[Index], std::min(Before.swimming.moves2[Index], Before.forester.moves2[Index]));
        Blocked += ((Maps.swimming.moves2[Index] == -1) && (Before.swimming.moves2[Index] != -1)) ? 1 : 0;
    }
    EXPECT_GT(Blocked, 1000);
    EXPECT_EQ(std::memcmp(Maps.forester.moves2, Before.forester.moves2, WORLD_SIZE), 0);
}


TEST(FOldGamePathfinding, OtherGroupsLeaveTheMapsAlone)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(12345);

    const s_MOVE_MODE_COST_MAPS Before = movement_mode_cost_maps[ARCANUS_PLANE];
    for(const FMoveAbilities & Abilities : {FMoveAbilities{}, FMoveAbilities{true, false, false, false, false}, FMoveAbilities{false, false, true, false, false},
        FMoveAbilities{true, true, true, false, false}, FMoveAbilities{true, false, true, true, false}, FMoveAbilities{true, false, true, false, true}})
    {
        OldGameBridge::CombineMoveCosts(EPlane::Arcanus, Abilities);
        EXPECT_EQ(std::memcmp(&movement_mode_cost_maps[ARCANUS_PLANE], &Before, sizeof(Before)), 0);
    }
}


// Do_Auto_Unit_Turn() depends on what a search leaves in these arrays.
TEST(FOldGamePathfinding, WritesABattlePathAsTheOldSearchDid)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(12345);

    FBattleBuffers Buffers;
    OldGameBridge::FindBattlePath(5, 5, 7, 6);
    ASSERT_EQ(movement_path_grid_cell_count, 2);
    EXPECT_EQ(Buffers.X[1], 7);
    EXPECT_EQ(Buffers.Y[1], 6);
    const size_t First = FBattleSquare{Buffers.X[0], Buffers.Y[0]}.ToIndex();
    const size_t Start = FBattleSquare{5, 5}.ToIndex();
    const size_t Last = FBattleSquare{7, 6}.ToIndex();
    EXPECT_EQ(Buffers.PathCosts[Start], 0);
    EXPECT_EQ(Buffers.PathCosts[Last], 5);      // 2 + 2, and 1 for the diagonal step

    std::array<int16_t, 2> Reversed{};
    std::memcpy(Reversed.data(), Buffers.MoveCosts.data(), sizeof(Reversed));
    EXPECT_EQ(Reversed[0], static_cast<int16_t>(Last));
    EXPECT_EQ(Reversed[1], static_cast<int16_t>(First));
    EXPECT_EQ(Buffers.MoveCosts[4], 2);

    // Nothing is touched when there is no path.
    Buffers.MoveCosts.fill(255);
    OldGameBridge::FindBattlePath(5, 5, 7, 6);
    EXPECT_EQ(movement_path_grid_cell_count, 0);
    EXPECT_EQ(Buffers.MoveCosts[0], 255);
}
