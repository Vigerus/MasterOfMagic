// The new map pathfinder against the old one, on random costs and on generated worlds.

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <memory>
#include <random>
#include <string>
#include <tuple>
#include <vector>

#include <gtest/gtest.h>

#include "IMapPathfinder.h"
#include "OldGameBridge.h"

#include "MOM_DAT.h"
#include "Terrain.h"

#include "Pathfinding/OldMapPathfinder.h"
#include "Support/OldGame.h"

namespace
{

// Without the distributions of the standard library, which give other numbers with every compiler.
class FDice
{
public:
    int Roll(int Min, int Max) { return Min + static_cast<int>(Numbers() % static_cast<uint32_t>(Max - Min + 1)); }
    FMapSquare RollSquare(int MinRow, int MaxRow)
    {
        const int X = Roll(0, WORLD_WIDTH - 1);
        return FMapSquare{static_cast<int16_t>(X), static_cast<int16_t>(Roll(MinRow, MaxRow))};
    }

private:
    std::mt19937 Numbers{12345};
};

// The old code reads outside of the array when it starts in the top or bottom row.
constexpr int FirstStartRow = 1;
constexpr int LastStartRow = WORLD_HEIGHT - 2;

FMapSquare RollStart(FDice & Dice)
{
    return Dice.RollSquare(FirstStartRow, LastStartRow);
}

FMapSquare RollTarget(FDice & Dice)
{
    return Dice.RollSquare(0, WORLD_HEIGHT - 1);
}

// Any square of those, or the given one when there is none.
FMapSquare RollOneOf(FDice & Dice, const std::array<bool, WORLD_SIZE> & Squares, FMapSquare Otherwise)
{
    const int Count = static_cast<int>(std::count(Squares.begin(), Squares.end(), true));
    if(Count == 0)
    {
        return Otherwise;
    }
    int Remaining = Dice.Roll(1, Count);
    const auto Found = std::find_if(Squares.begin(), Squares.end(), [&Remaining](bool bValue) { return bValue && (--Remaining == 0); });
    return FMapSquare::FromIndex(static_cast<size_t>(Found - Squares.begin()));
}

} // namespace


// Costs up to 254, so many totals go over 255.
TEST(FMapPathfinderRandomCostsTest, FindsTheSame)
{
    const std::unique_ptr<IMapPathfinder> Pathfinder = CreateMapPathfinder();
    FDice Dice;
    for(int Count = 0; Count < 600; Count++)
    {
        const int ImpassablePercent = Dice.Roll(0, 60);
        const int MaxCost = std::array{1, 4, 20, 254}[static_cast<size_t>(Count % 4)];
        FMapMoveCosts Costs;
        for(uint8_t & Cost : Costs)
        {
            Cost = (Dice.Roll(1, 100) <= ImpassablePercent) ? ImpassableMoveCost : static_cast<uint8_t>(Dice.Roll(0, MaxCost));
        }
        const FMapSquare From = RollStart(Dice);
        // Sometimes the row of the start has no passable square.
        if(Count % 20 == 0)
        {
            std::fill_n(Costs.begin() + (From.Y * WORLD_WIDTH), WORLD_WIDTH, ImpassableMoveCost);
        }

        const FOldMapSearch OldSearch(Costs, From);
        ASSERT_EQ(Pathfinder->FindReachable(Costs, From), OldSearch.FindReachable()) << "map " << Count;
        for(int PathCount = 0; PathCount < 20; PathCount++)
        {
            const FMapSquare To = RollTarget(Dice);
            if(Costs[To.ToIndex()] != ImpassableMoveCost)
            {
                ASSERT_EQ(Pathfinder->FindPath(Costs, From, To), OldSearch.CollectPath(To)) << "map " << Count;
            }
        }
    }
}


class FMapPathfinderOldWorldTest : public testing::TestWithParam<std::tuple<uint32_t, EPlane>>
{
protected:
    // A few turns, so that units and towns are in the way.
    void StartWorld()
    {
        FOldGame::StartNewWorld(std::get<0>(GetParam()));
        for(int Turn = 0; Turn < 10; Turn++)
        {
            FOldGame::PlayTurn();
        }
        Plane = std::get<1>(GetParam());
        Pathfinder = CreateMapPathfinder();
        OldPathfinder = std::make_unique<FOldMapPathfinder>();
    }

    std::unique_ptr<IMapPathfinder> Pathfinder;
    std::unique_ptr<FOldMapPathfinder> OldPathfinder;
    EPlane Plane = EPlane::Arcanus;
    FDice Dice;
};


TEST_P(FMapPathfinderOldWorldTest, FindsTheSamePaths)
{
    SKIP_WITHOUT_OLD_GAME();
    StartWorld();

    const FTerrainMoveCosts Terrain = OldGameBridge::ReadTerrainMoveCosts(Plane);
    std::vector<FMapMoveCosts> TestedCosts;
    int FoundCount = 0;
    int OtherNearbyCount = 0;
    std::chrono::duration<double, std::milli> OldTime{};
    std::chrono::duration<double, std::milli> NewTime{};
    for(int Combination = 0; Combination < AbilityCombinationCount; Combination++)
    {
        const FMoveAbilities Abilities = MakeAbilities(Combination);
        const FMapMoveCosts TerrainCosts = Pathfinder->CombineMoveCosts(Terrain, Abilities);
        ASSERT_EQ(TerrainCosts, OldPathfinder->CombineMoveCosts(Abilities, Plane)) << "abilities " << Combination;

        // Many combinations move in the same way, for example everyone who also flies. One of them is enough.
        if(std::find(TestedCosts.begin(), TestedCosts.end(), TerrainCosts) != TestedCosts.end())
        {
            continue;
        }
        TestedCosts.push_back(TerrainCosts);

        for(int Count = 0; Count < 2000; Count++)
        {
            // Every other target can be reached, or most paths would be empty.
            const FMapSquare From = RollStart(Dice);
            const FMapSquare Anywhere = RollTarget(Dice);
            const FMapSquare To = (Count % 2 == 0) ? Anywhere : RollOneOf(Dice, Pathfinder->FindReachable(TerrainCosts, From), Anywhere);

            const FMapMoveCosts HumanCosts = OldPathfinder->MakeCosts(0, Abilities, Plane, From, To);
            const FMapMoveCosts AiCosts = OldPathfinder->MakeCosts(1, Abilities, Plane, From, To);
            const auto OldStart = std::chrono::steady_clock::now();
            const std::vector<FMapPathStep> OldPath = OldPathfinder->FindPath(0, Abilities, Plane, From, To);
            const std::vector<FMapPathStep> OldNearbyPath = OldPathfinder->FindPath(1, Abilities, Plane, From, To);
            const auto NewStart = std::chrono::steady_clock::now();
            const std::vector<FMapPathStep> Path = Pathfinder->FindPath(HumanCosts, From, To);
            const std::vector<FMapPathStep> NearbyPath = Pathfinder->FindPathNearby(AiCosts, From, To);
            const auto NewEnd = std::chrono::steady_clock::now();
            OldTime += NewStart - OldStart;
            NewTime += NewEnd - NewStart;

            ASSERT_EQ(Path, OldPath) << "abilities " << Combination << ", " << From.X << "," << From.Y << " to " << To.X << "," << To.Y;
            ASSERT_EQ(NearbyPath, OldNearbyPath) << "abilities " << Combination << ", " << From.X << "," << From.Y << " to " << To.X << "," << To.Y;
            FoundCount += Path.empty() ? 0 : 1;
            OtherNearbyCount += (NearbyPath != Pathfinder->FindPath(AiCosts, From, To)) ? 1 : 0;
        }
    }
    std::cout << TestedCosts.size() << " ways of moving, " << FoundCount << " paths found, " << OtherNearbyCount
        << " different nearby; old " << OldTime.count() << " ms, new " << NewTime.count() << " ms\n";
    EXPECT_GE(TestedCosts.size(), 7u);
    EXPECT_GT(FoundCount, 5000);
    EXPECT_GT(OtherNearbyCount, 100);
}


// The road builders use the same search, with 1 for a road and 2 for the rest of the island.
TEST_P(FMapPathfinderOldWorldTest, FindsTheSameWaysForRoads)
{
    SKIP_WITHOUT_OLD_GAME();
    StartWorld();

    const size_t PlaneStart = static_cast<size_t>(Plane) * WORLD_SIZE;
    int FoundCount = 0;
    for(int Count = 0; Count < 2000; Count++)
    {
        const FMapSquare From = RollStart(Dice);
        const uint8_t Island = _landmasses[PlaneStart + From.ToIndex()];
        FMapMoveCosts Costs;
        for(size_t Index = 0; Index < Costs.size(); Index++)
        {
            // Every fourth square is a road.
            const bool bRoad = (Dice.Roll(1, 4) == 1);
            _map_square_flags[PlaneStart + Index] = bRoad ? uint8_t{MSF_ROAD} : uint8_t{0};
            const uint8_t Cost = bRoad ? uint8_t{1} : uint8_t{2};
            Costs[Index] = (_landmasses[PlaneStart + Index] == Island) ? Cost : ImpassableMoveCost;
        }
        const FMapSquare To = RollOneOf(Dice, Pathfinder->FindReachable(Costs, From), RollTarget(Dice));

        std::vector<FMapPathStep> OldPath = OldPathfinder->FindRoadPath(Plane, From, To);
        for(FMapPathStep & Step : OldPath)
        {
            Step.Cost = Costs[Step.Square.ToIndex()];
        }
        // On the sea the old function does not even search.
        if(Island != 0)
        {
            ASSERT_EQ(Pathfinder->FindPath(Costs, From, To), OldPath) << From.X << "," << From.Y << " to " << To.X << "," << To.Y;
            FoundCount += OldPath.empty() ? 0 : 1;
        }
    }
    EXPECT_GT(FoundCount, 200);
}


INSTANTIATE_TEST_SUITE_P(Worlds, FMapPathfinderOldWorldTest,
    testing::Combine(testing::Values(12345u, 42u, 777u), testing::Values(EPlane::Arcanus, EPlane::Myrror)),
    [](const testing::TestParamInfo<std::tuple<uint32_t, EPlane>> & Info)
    {
        return "Seed" + std::to_string(std::get<0>(Info.param)) + ((std::get<1>(Info.param) == EPlane::Arcanus) ? "Arcanus" : "Myrror");
    });
