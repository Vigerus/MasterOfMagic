// The new battle pathfinder against the old one, on random battlefields. Needs no files of the game.

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <memory>
#include <random>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "IBattlePathfinder.h"

#include "Pathfinding/OldBattlePathfinder.h"

namespace
{

constexpr size_t SearchCount = 10000;      // for the time

struct FBattlefield
{
    FBattleMoveCosts Costs;
    FBattleSquare From;
    FBattleSquare To;
};

// Without the distributions of the standard library, which give other numbers with every compiler.
class FBattlefieldGenerator
{
public:
    // 10 to 60 % of the squares are impassable, the others cost up to MaxCost. The target is passable.
    FBattlefield Make(int MaxCost)
    {
        FBattlefield Field;
        const int ImpassablePercent = Roll(10, 60);
        for(uint8_t & Cost : Field.Costs)
        {
            Cost = (Roll(1, 100) <= ImpassablePercent) ? uint8_t{255} : static_cast<uint8_t>(Roll(1, MaxCost));
        }
        Field.From = FBattleSquare::FromIndex(static_cast<size_t>(Roll(0, BattleSize - 1)));
        Field.To = FBattleSquare::FromIndex(static_cast<size_t>(Roll(0, BattleSize - 1)));
        Field.Costs[Field.To.ToIndex()] = 2;
        return Field;
    }

    int Roll(int Min, int Max) { return Min + static_cast<int>(Numbers() % static_cast<uint32_t>(Max - Min + 1)); }

private:
    std::mt19937 Numbers{12345};
};

} // namespace


class FBattlePathfinderOldCodeTest : public testing::Test
{
protected:
    const std::unique_ptr<IBattlePathfinder> NewPathfinder = CreateBattlePathfinder();
    FOldBattlePathfinder OldPathfinder;
    FBattlefieldGenerator Generator;
};


TEST_F(FBattlePathfinderOldCodeTest, FindsTheSamePaths)
{
    int FoundCount = 0;
    int DifferentSumCount = 0;
    for(int Count = 0; Count < 5000; Count++)
    {
        const FBattlefield Field = Generator.Make(4);
        const std::vector<FBattlePathStep> Path = NewPathfinder->FindPath(Field.Costs, Field.From, Field.To);
        ASSERT_EQ(Path, OldPathfinder.FindPath(Field.Costs, Field.From, Field.To)) << "battlefield " << Count;
        FoundCount += Path.empty() ? 0 : 1;

        // Now and then the total cost is not the sum of the steps, as the search stops too early.
        int Sum = 0;
        FBattleSquare Previous = Field.From;
        for(const FBattlePathStep & Step : Path)
        {
            const bool bIsDiagonal = (Step.Square.X != Previous.X) && (Step.Square.Y != Previous.Y);
            Sum += Field.Costs[Step.Square.ToIndex()] + (bIsDiagonal ? 1 : 0);
            Previous = Step.Square;
        }
        DifferentSumCount += (!Path.empty() && (Path.back().TotalCost != Sum)) ? 1 : 0;
    }
    EXPECT_GT(FoundCount, 3000);
    EXPECT_GT(DifferentSumCount, 0);
}


// The order of the neighbours decides only now and then, so this looks at every square of a battlefield.
TEST_F(FBattlePathfinderOldCodeTest, FindsTheSamePathsToEverySquare)
{
    for(int Count = 0; Count < 400; Count++)
    {
        const FBattlefield Field = Generator.Make(4);
        OldPathfinder.FindPath(Field.Costs, Field.From, Field.To);
        for(size_t Index = 0; Index < BattleSize; Index++)
        {
            const FBattleSquare To = FBattleSquare::FromIndex(Index);
            ASSERT_EQ(NewPathfinder->FindPath(Field.Costs, Field.From, To), OldPathfinder.CollectPath(To))
                << "battlefield " << Count << ", square " << Index;
        }
    }
}


TEST_F(FBattlePathfinderOldCodeTest, FindsTheSameReachableSquares)
{
    for(int Count = 0; Count < 5000; Count++)
    {
        // Every fifth has costs that let the totals go over 255.
        const FBattlefield Field = Generator.Make((Count % 5 == 0) ? 60 : 4);
        const int MovesLeft = (Count % 5 == 0) ? Generator.Roll(0, 300) : Generator.Roll(0, 20);
        ASSERT_EQ(NewPathfinder->FindReachable(Field.Costs, Field.From, MovesLeft), OldPathfinder.FindReachable(Field.Costs, Field.From, MovesLeft))
            << "battlefield " << Count;
    }
}


// Prints how long both take, for whoever changes the search. There is no limit, as it depends on the computer.
TEST_F(FBattlePathfinderOldCodeTest, MeasuresTheTime)
{
    std::vector<FBattlefield> Fields;
    for(int Count = 0; Count < 500; Count++)
    {
        Fields.push_back(Generator.Make(4));
    }

    const auto Measure = [&Fields](auto & Pathfinder)
    {
        size_t StepCount = 0;
        const auto Start = std::chrono::steady_clock::now();
        for(size_t Count = 0; Count < SearchCount; Count++)
        {
            const FBattlefield & Field = Fields[Count % Fields.size()];
            StepCount += Pathfinder.FindPath(Field.Costs, Field.From, Field.To).size();
        }
        const std::chrono::duration<double, std::milli> Time = std::chrono::steady_clock::now() - Start;
        return std::pair{Time.count(), StepCount};
    };
    const auto [OldTime, OldStepCount] = Measure(OldPathfinder);
    const auto [NewTime, NewStepCount] = Measure(*NewPathfinder);
    std::cout << SearchCount << " battle searches: old " << OldTime << " ms, new " << NewTime << " ms\n";
    EXPECT_EQ(NewStepCount, OldStepCount);
}
