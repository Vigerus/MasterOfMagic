#include <array>
#include <cstdint>
#include <memory>
#include <vector>

#include <gtest/gtest.h>

#include "IMapPathfinder.h"

namespace
{

FMapMoveCosts MakeCosts(uint8_t Cost)
{
    FMapMoveCosts Costs;
    Costs.fill(Cost);
    return Costs;
}

void SetRow(FMapMoveCosts & Costs, int16_t Row, uint8_t Cost)
{
    for(int16_t X = 0; X < WORLD_WIDTH; X++)
    {
        Costs[FMapSquare{X, Row}.ToIndex()] = Cost;
    }
}

void SetColumn(FMapMoveCosts & Costs, int16_t Column, uint8_t Cost)
{
    for(int16_t Y = 0; Y < WORLD_HEIGHT; Y++)
    {
        Costs[FMapSquare{Column, Y}.ToIndex()] = Cost;
    }
}

std::vector<FMapSquare> GetSquares(const std::vector<FMapPathStep> & Path)
{
    std::vector<FMapSquare> Squares;
    for(const FMapPathStep & Step : Path)
    {
        Squares.push_back(Step.Square);
    }
    return Squares;
}

int GetTotalCost(const std::vector<FMapPathStep> & Path)
{
    int TotalCost = 0;
    for(const FMapPathStep & Step : Path)
    {
        TotalCost += Step.Cost;
    }
    return TotalCost;
}

// The costs of every terrain are different, so a test sees which map was used. Index 0 is a road, 1 impassable, 2 anything else.
FTerrainMoveCosts MakeTerrain()
{
    const auto MakeTerrainCosts = [](uint8_t Cost)
    {
        FMapMoveCosts Costs = MakeCosts(Cost);
        Costs[0] = 0;
        Costs[1] = ImpassableMoveCost;
        return Costs;
    };

    FTerrainMoveCosts Terrain;
    Terrain.Walking = MakeTerrainCosts(6);
    Terrain.Forester = MakeTerrainCosts(4);
    Terrain.Mountaineer = MakeTerrainCosts(3);
    Terrain.Swimming = MakeTerrainCosts(2);
    Terrain.Sailing = MakeTerrainCosts(5);
    Terrain.Roads.fill(false);
    Terrain.Roads[0] = true;
    return Terrain;
}

} // namespace


class FMapPathfinderTest : public testing::Test
{
protected:
    const std::unique_ptr<IMapPathfinder> Pathfinder = CreateMapPathfinder();
};


TEST_F(FMapPathfinderTest, GoesStraight)
{
    const std::vector<FMapPathStep> Expected = {{{11, 10}, 2}, {{12, 10}, 2}, {{13, 10}, 2}};
    EXPECT_EQ(Pathfinder->FindPath(MakeCosts(2), {10, 10}, {13, 10}), Expected);
    EXPECT_EQ(Pathfinder->FindPathNearby(MakeCosts(2), {10, 10}, {13, 10}), Expected);
}


TEST_F(FMapPathfinderTest, GoesDiagonallyForTheSameCost)
{
    const std::vector<FMapSquare> Expected = {{11, 11}, {12, 12}, {13, 13}};
    EXPECT_EQ(GetSquares(Pathfinder->FindPath(MakeCosts(2), {10, 10}, {13, 13})), Expected);
}


TEST_F(FMapPathfinderTest, GoesAroundAnObstacle)
{
    // A wall with one gap.
    FMapMoveCosts Costs = MakeCosts(2);
    SetColumn(Costs, 12, ImpassableMoveCost);
    SetColumn(Costs, 40, ImpassableMoveCost);
    Costs[FMapSquare{12, 15}.ToIndex()] = 2;

    const std::vector<FMapPathStep> Path = Pathfinder->FindPath(Costs, {11, 10}, {13, 10});
    ASSERT_EQ(Path.size(), 10u);
    EXPECT_EQ(Path[4].Square, (FMapSquare{12, 15}));
    EXPECT_EQ(Path.back().Square, (FMapSquare{13, 10}));
}


TEST_F(FMapPathfinderTest, PrefersTheCheaperWay)
{
    FMapMoveCosts Costs = MakeCosts(6);
    SetRow(Costs, 12, 1);

    // Down to the road, along it, and up again.
    const std::vector<FMapPathStep> Path = Pathfinder->FindPath(Costs, {10, 10}, {20, 10});
    EXPECT_EQ(Path.size(), 10u);
    EXPECT_EQ(GetTotalCost(Path), 6 + 7 + 6 + 6);
}


TEST_F(FMapPathfinderTest, GoesOverTheLeftAndRightEdge)
{
    const std::vector<FMapSquare> ToTheLeft = {{0, 10}, {59, 10}, {58, 10}};
    const std::vector<FMapSquare> ToTheRight = {{59, 10}, {0, 10}, {1, 10}};
    EXPECT_EQ(GetSquares(Pathfinder->FindPath(MakeCosts(2), {1, 10}, {58, 10})), ToTheLeft);
    EXPECT_EQ(GetSquares(Pathfinder->FindPath(MakeCosts(2), {58, 10}, {1, 10})), ToTheRight);
    EXPECT_EQ(GetSquares(Pathfinder->FindPathNearby(MakeCosts(2), {1, 10}, {58, 10})), ToTheLeft);
    EXPECT_EQ(GetSquares(Pathfinder->FindPathNearby(MakeCosts(2), {58, 10}, {1, 10})), ToTheRight);

    const std::vector<FMapSquare> Diagonal = {{59, 11}, {58, 12}};
    EXPECT_EQ(GetSquares(Pathfinder->FindPath(MakeCosts(2), {0, 10}, {58, 12})), Diagonal);
}


TEST_F(FMapPathfinderTest, FindsNothingWhereThereIsNoWay)
{
    FMapMoveCosts Costs = MakeCosts(2);
    SetRow(Costs, 20, ImpassableMoveCost);
    EXPECT_TRUE(Pathfinder->FindPath(Costs, {10, 10}, {10, 30}).empty());
    EXPECT_TRUE(Pathfinder->FindPathNearby(Costs, {10, 10}, {10, 30}).empty());
    EXPECT_TRUE(Pathfinder->FindPath(Costs, {10, 10}, {10, 20}).empty());
    EXPECT_TRUE(Pathfinder->FindPath(Costs, {10, 10}, {10, 10}).empty());
}


// The original moves to the west of column 0 with X = -1.
TEST_F(FMapPathfinderTest, TakesSquaresByTheirIndex)
{
    const std::vector<FMapSquare> Expected = {{59, 9}};
    EXPECT_EQ(GetSquares(Pathfinder->FindPath(MakeCosts(2), {0, 10}, {-1, 10})), Expected);
    EXPECT_TRUE(Pathfinder->FindPath(MakeCosts(2), {0, 10}, {0, -1}).empty());
    EXPECT_TRUE(Pathfinder->FindPath(MakeCosts(2), {0, 10}, {0, WORLD_HEIGHT}).empty());
    EXPECT_TRUE(Pathfinder->FindPath(MakeCosts(2), {0, WORLD_HEIGHT}, {0, 10}).empty());
}


TEST_F(FMapPathfinderTest, NeverEntersTheTopAndBottomRow)
{
    const FMapMoveCosts Costs = MakeCosts(2);
    EXPECT_TRUE(Pathfinder->FindPath(Costs, {10, 5}, {10, 0}).empty());
    EXPECT_TRUE(Pathfinder->FindPath(Costs, {10, 35}, {10, 39}).empty());
    EXPECT_EQ(Pathfinder->FindPath(Costs, {10, 5}, {10, 1}).size(), 4u);
    EXPECT_EQ(Pathfinder->FindPath(Costs, {10, 35}, {10, 38}).size(), 3u);

    // Unless the start is there.
    EXPECT_EQ(Pathfinder->FindPath(Costs, {10, 0}, {12, 0}).size(), 2u);
    EXPECT_EQ(Pathfinder->FindPath(Costs, {10, 0}, {12, 5}).size(), 5u);
    EXPECT_EQ(Pathfinder->FindPath(Costs, {10, 39}, {12, 39}).size(), 2u);
    EXPECT_EQ(Pathfinder->FindPath(Costs, {10, 39}, {12, 35}).size(), 4u);
}


TEST_F(FMapPathfinderTest, FindsNothingFromARowWithoutAnyPassableSquare)
{
    FMapMoveCosts Costs = MakeCosts(2);
    SetRow(Costs, 10, ImpassableMoveCost);
    EXPECT_TRUE(Pathfinder->FindPath(Costs, {10, 10}, {10, 11}).empty());

    // One passable square anywhere in the row is enough.
    Costs[FMapSquare{40, 10}.ToIndex()] = 2;
    EXPECT_EQ(Pathfinder->FindPath(Costs, {10, 10}, {10, 11}).size(), 1u);
}


TEST_F(FMapPathfinderTest, WrapsTotalCostsAround)
{
    // The only way is along one row, to the right.
    FMapMoveCosts Costs = MakeCosts(ImpassableMoveCost);
    for(int16_t X = 11; X <= 13; X++)
    {
        Costs[FMapSquare{X, 10}.ToIndex()] = 100;
    }
    // The third costs 300, which becomes 44, and now the cheapest way to the others leads through it: a circle, also for the first one.
    EXPECT_TRUE(Pathfinder->FindPath(Costs, {10, 10}, {13, 10}).empty());
    EXPECT_TRUE(Pathfinder->FindPath(Costs, {10, 10}, {11, 10}).empty());
    EXPECT_TRUE((Pathfinder->FindReachable(Costs, {10, 10})[FMapSquare{13, 10}.ToIndex()]));

    // Exactly 255 means unreached.
    for(int16_t X = 11; X <= 13; X++)
    {
        Costs[FMapSquare{X, 10}.ToIndex()] = 85;
    }
    EXPECT_EQ(Pathfinder->FindPath(Costs, {10, 10}, {12, 10}).size(), 2u);
    EXPECT_FALSE((Pathfinder->FindReachable(Costs, {10, 10})[FMapSquare{13, 10}.ToIndex()]));
}


TEST_F(FMapPathfinderTest, FindsReachableSquares)
{
    FMapMoveCosts Costs = MakeCosts(ImpassableMoveCost);
    const std::vector<FMapSquare> Island = {{0, 10}, {59, 11}, {58, 10}};
    for(const FMapSquare Square : Island)
    {
        Costs[Square.ToIndex()] = 2;
    }
    Costs[FMapSquare{30, 10}.ToIndex()] = 2;

    // Not the start itself.
    std::array<bool, WORLD_SIZE> Expected{};
    Expected[Island[1].ToIndex()] = true;
    Expected[Island[2].ToIndex()] = true;
    EXPECT_EQ(Pathfinder->FindReachable(Costs, Island[0]), Expected);
}


TEST_F(FMapPathfinderTest, LooksNearbyFirst)
{
    // From column 10 to 18 the box is 8 to 20, and from row 10 to 14 it is 9 to 15. The cheap row is outside of it.
    FMapMoveCosts Costs = MakeCosts(6);
    SetRow(Costs, 16, 1);
    const FMapSquare From{10, 10};
    const FMapSquare To{18, 14};
    EXPECT_EQ(GetTotalCost(Pathfinder->FindPathNearby(Costs, From, To)), 8 * 6);
    EXPECT_LT(GetTotalCost(Pathfinder->FindPath(Costs, From, To)), 8 * 6);

    // The last row of the box.
    SetRow(Costs, 16, 6);
    SetRow(Costs, 15, 1);
    EXPECT_EQ(Pathfinder->FindPathNearby(Costs, From, To), Pathfinder->FindPath(Costs, From, To));

    // No way in the box, so everywhere.
    FMapMoveCosts Blocked = MakeCosts(2);
    SetColumn(Blocked, 14, ImpassableMoveCost);
    Blocked[FMapSquare{14, 30}.ToIndex()] = 2;
    EXPECT_FALSE(Pathfinder->FindPathNearby(Blocked, From, To).empty());
    EXPECT_EQ(Pathfinder->FindPathNearby(Blocked, From, To), Pathfinder->FindPath(Blocked, From, To));
}


TEST_F(FMapPathfinderTest, LooksNearbyInAllColumnsWhenTheBoxHasOnlyOne)
{
    FMapMoveCosts Costs = MakeCosts(6);
    SetColumn(Costs, 13, 1);
    const std::vector<FMapPathStep> Path = Pathfinder->FindPathNearby(Costs, {10, 10}, {10, 22});
    EXPECT_LT(GetTotalCost(Path), 12 * 6);
    EXPECT_EQ(Path, Pathfinder->FindPath(Costs, {10, 10}, {10, 22}));
}


TEST_F(FMapPathfinderTest, LooksNearbyAtTheBottomOfTheMap)
{
    const FMapMoveCosts Costs = MakeCosts(2);
    EXPECT_EQ(Pathfinder->FindPathNearby(Costs, {10, 10}, {12, 38}).size(), 28u);
    EXPECT_EQ(Pathfinder->FindPathNearby(Costs, {10, 39}, {12, 1}).size(), 38u);
}


TEST_F(FMapPathfinderTest, CombinesMoveCosts)
{
    const FTerrainMoveCosts Terrain = MakeTerrain();
    const auto Combine = [this, &Terrain](const FMoveAbilities & Abilities)
    {
        const FMapMoveCosts Costs = Pathfinder->CombineMoveCosts(Terrain, Abilities);
        return std::vector<int>{Costs[0], Costs[1], Costs[2]};
    };
    const auto MakeAbilities = [](bool bForester, bool bMountaineer, bool bSwimming, bool bSailing, bool bFlying)
    {
        return FMoveAbilities{bForester, bMountaineer, bSwimming, bSailing, bFlying};
    };

    EXPECT_EQ(Combine({}), (std::vector<int>{0, 255, 6}));
    EXPECT_EQ(Combine(MakeAbilities(true, false, false, false, false)), (std::vector<int>{0, 255, 4}));
    EXPECT_EQ(Combine(MakeAbilities(false, true, false, false, false)), (std::vector<int>{0, 255, 3}));
    EXPECT_EQ(Combine(MakeAbilities(false, false, true, false, false)), (std::vector<int>{0, 255, 2}));
    EXPECT_EQ(Combine(MakeAbilities(true, true, false, false, false)), (std::vector<int>{0, 255, 1}));
    EXPECT_EQ(Combine(MakeAbilities(true, true, true, false, false)), (std::vector<int>{1, 1, 1}));
    EXPECT_EQ(Combine(MakeAbilities(true, true, true, true, false)), (std::vector<int>{0, 255, 5}));
    EXPECT_EQ(Combine(MakeAbilities(true, true, true, true, true)), (std::vector<int>{0, 2, 2}));

    // Swimming gets lost.
    EXPECT_EQ(Combine(MakeAbilities(true, false, true, false, false)), (std::vector<int>{0, 255, 4}));
    EXPECT_EQ(Combine(MakeAbilities(false, true, true, false, false)), (std::vector<int>{0, 255, 3}));
}
