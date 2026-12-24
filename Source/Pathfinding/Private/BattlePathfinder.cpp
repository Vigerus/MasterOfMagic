#include "IBattlePathfinder.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#include "GridSearch.h"

namespace
{

template<int DiagonalExtraCost>
struct TBattleRules
{
    static constexpr int Width = BattleWidth;
    static constexpr int Height = BattleHeight;
    static constexpr bool bWrapsAround = false;
    static constexpr std::array<FGridStep, 8> Steps =
    {{
        {1, -1, DiagonalExtraCost}, {-1, 1, DiagonalExtraCost}, {1, 1, DiagonalExtraCost}, {-1, -1, DiagonalExtraCost},
        {0, -1}, {0, 1}, {-1, 0}, {1, 0}
    }};
};


template<int DiagonalExtraCost>
TGridSearch<TBattleRules<DiagonalExtraCost>> SearchBattlefield(const FBattleMoveCosts & Costs, FBattleSquare From)
{
    // Original bug: the last two rows are never entered.
    constexpr int SearchedRows = BattleHeight - 2;

    TGridSearch<TBattleRules<DiagonalExtraCost>> Search(Costs, From.ToIndex());
    EGridWayChange Change;
    do
    {
        Change = EGridWayChange::None;
        for(int Row = 0; Row < SearchedRows; Row++)
        {
            Change = std::max(Change, Search.SearchRow(Row));
        }
    }
    // Original bug: a way that only got cheaper is not passed on, so the total costs behind it can stay too high.
    while(Change == EGridWayChange::OtherWay);
    return Search;
}


bool IsOnBattlefield(FBattleSquare Square)
{
    return (Square.X >= 0) && (Square.X < BattleWidth) && (Square.Y >= 0) && (Square.Y < BattleHeight);
}


class FBattlePathfinder final : public IBattlePathfinder
{
public:
    std::vector<FBattlePathStep> FindPath(const FBattleMoveCosts & Costs, FBattleSquare From, FBattleSquare To) const override;
    std::array<bool, BattleSize> FindReachable(const FBattleMoveCosts & Costs, FBattleSquare From, int MovesLeft) const override;
};

} // namespace


std::vector<FBattlePathStep> FBattlePathfinder::FindPath(const FBattleMoveCosts & Costs, FBattleSquare From, FBattleSquare To) const
{
    constexpr uint8_t Impassable = 255;

    if(!IsOnBattlefield(From) || !IsOnBattlefield(To) || (Costs[To.ToIndex()] == Impassable))
    {
        return {};
    }
    const auto Search = SearchBattlefield<1>(Costs, From);
    return Search.template CollectPath<FBattlePathStep>(To.ToIndex(),
        [&Search](size_t Index) { return FBattlePathStep{FBattleSquare::FromIndex(Index), Search.GetTotalCost(Index)}; });
}


std::array<bool, BattleSize> FBattlePathfinder::FindReachable(const FBattleMoveCosts & Costs, FBattleSquare From, int MovesLeft) const
{
    std::array<bool, BattleSize> Reachable{};
    if(!IsOnBattlefield(From))
    {
        return Reachable;
    }

    const auto Search = SearchBattlefield<0>(Costs, From);
    for(size_t Index = 0; Index < Reachable.size(); Index++)
    {
        const bool bHasWay = Search.HasWayTo(Index) || (Index == From.ToIndex());
        Reachable[Index] = bHasWay && (MovesLeft > Search.GetTotalCost(Index) - Costs[Index]);
    }
    return Reachable;
}


std::unique_ptr<IBattlePathfinder> CreateBattlePathfinder()
{
    return std::make_unique<FBattlePathfinder>();
}
