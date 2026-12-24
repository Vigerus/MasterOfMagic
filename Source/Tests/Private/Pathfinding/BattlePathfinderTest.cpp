#include <array>
#include <cstdint>
#include <memory>
#include <vector>

#include <gtest/gtest.h>

#include "IBattlePathfinder.h"

namespace
{

constexpr uint8_t Impassable = 255;

FBattleMoveCosts MakeCosts(uint8_t Cost)
{
    FBattleMoveCosts Costs;
    Costs.fill(Cost);
    return Costs;
}

} // namespace


class FBattlePathfinderTest : public testing::Test
{
protected:
    const std::unique_ptr<IBattlePathfinder> Pathfinder = CreateBattlePathfinder();
};


TEST_F(FBattlePathfinderTest, GoesStraight)
{
    const std::vector<FBattlePathStep> Expected = {{{6, 5}, 2}, {{7, 5}, 4}, {{8, 5}, 6}};
    EXPECT_EQ(Pathfinder->FindPath(MakeCosts(2), {5, 5}, {8, 5}), Expected);
}


TEST_F(FBattlePathfinderTest, PaysOneMoreForADiagonalStep)
{
    const std::vector<FBattlePathStep> Diagonal = {{{6, 6}, 3}, {{7, 7}, 6}};
    EXPECT_EQ(Pathfinder->FindPath(MakeCosts(2), {5, 5}, {7, 7}), Diagonal);

    // Two straight steps cost as much as a diagonal one here, and the diagonal comes first.
    const std::vector<FBattlePathStep> Expected = {{{6, 6}, 2}};
    EXPECT_EQ(Pathfinder->FindPath(MakeCosts(1), {5, 5}, {6, 6}), Expected);
}


TEST_F(FBattlePathfinderTest, GoesAroundAnObstacle)
{
    // A wall from the top down to row 7.
    FBattleMoveCosts Costs = MakeCosts(2);
    for(int16_t Y = 0; Y <= 7; Y++)
    {
        Costs[FBattleSquare{10, Y}.ToIndex()] = Impassable;
    }
    const std::vector<FBattlePathStep> Path = Pathfinder->FindPath(Costs, {9, 5}, {11, 5});
    ASSERT_EQ(Path.size(), 6u);
    EXPECT_EQ(Path[2].Square, (FBattleSquare{10, 8}));
    EXPECT_EQ(Path.back(), (FBattlePathStep{{11, 5}, 14}));
}


TEST_F(FBattlePathfinderTest, FindsNothingWhereThereIsNoWay)
{
    FBattleMoveCosts Costs = MakeCosts(2);
    for(int16_t Y = 0; Y < BattleHeight; Y++)
    {
        Costs[FBattleSquare{10, Y}.ToIndex()] = Impassable;
    }
    EXPECT_TRUE(Pathfinder->FindPath(Costs, {5, 5}, {15, 5}).empty());
    EXPECT_TRUE(Pathfinder->FindPath(Costs, {5, 5}, {10, 5}).empty());
    EXPECT_TRUE(Pathfinder->FindPath(Costs, {5, 5}, {5, 5}).empty());

    // Not over the edge.
    EXPECT_TRUE(Pathfinder->FindPath(Costs, {0, 5}, {20, 5}).empty());
}


TEST_F(FBattlePathfinderTest, FindsNothingOutsideOfTheField)
{
    const FBattleMoveCosts Costs = MakeCosts(2);
    const FBattleSquare Inside{5, 5};
    for(const FBattleSquare Outside : {FBattleSquare{-1, 5}, FBattleSquare{BattleWidth, 5}, FBattleSquare{5, -1}, FBattleSquare{5, BattleHeight}})
    {
        EXPECT_TRUE(Pathfinder->FindPath(Costs, Inside, Outside).empty());
        EXPECT_TRUE(Pathfinder->FindPath(Costs, Outside, Inside).empty());
        EXPECT_EQ(Pathfinder->FindReachable(Costs, Outside, 10), (std::array<bool, BattleSize>{}));
    }
}


TEST_F(FBattlePathfinderTest, NeverEntersTheLastTwoRows)
{
    const FBattleMoveCosts Costs = MakeCosts(2);
    EXPECT_EQ(Pathfinder->FindPath(Costs, {5, 17}, {5, 19}).size(), 2u);
    EXPECT_TRUE(Pathfinder->FindPath(Costs, {5, 17}, {5, 20}).empty());
    EXPECT_TRUE(Pathfinder->FindPath(Costs, {5, 21}, {5, 20}).empty());
    EXPECT_EQ(Pathfinder->FindPath(Costs, {5, 20}, {5, 19}).size(), 1u);
}


TEST_F(FBattlePathfinderTest, ReachesASquareWithLessThanItCosts)
{
    FBattleMoveCosts Costs = MakeCosts(4);
    const FBattleSquare From{5, 5};
    Costs[From.ToIndex()] = Impassable;     // its own unit is there

    // 1 left: one square in every direction, also diagonally.
    std::array<bool, BattleSize> Expected{};
    for(int16_t X = 4; X <= 6; X++)
    {
        for(int16_t Y = 4; Y <= 6; Y++)
        {
            Expected[FBattleSquare{X, Y}.ToIndex()] = true;
        }
    }
    EXPECT_EQ(Pathfinder->FindReachable(Costs, From, 1), Expected);
    EXPECT_EQ(Pathfinder->FindReachable(Costs, From, 4), Expected);
    EXPECT_NE(Pathfinder->FindReachable(Costs, From, 5), Expected);

    // Nothing left: only where it stands.
    std::array<bool, BattleSize> OnlyStart{};
    OnlyStart[From.ToIndex()] = true;
    EXPECT_EQ(Pathfinder->FindReachable(Costs, From, 0), OnlyStart);
}
