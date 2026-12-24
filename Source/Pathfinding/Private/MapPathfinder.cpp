#include "IMapPathfinder.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#include "GridSearch.h"

namespace
{

constexpr uint8_t FlyingCost = 2;
constexpr uint8_t PathfindingCost = 1;      // forester and mountaineer together

struct FMapRules
{
    static constexpr int Width = WORLD_WIDTH;
    static constexpr int Height = WORLD_HEIGHT;
    static constexpr bool bWrapsAround = true;
    static constexpr std::array<FGridStep, 8> Steps =
    {{
        {-1, -1}, {0, -1}, {1, -1},
        {-1,  0},          {1,  0},
        {-1,  1}, {0,  1}, {1,  1}
    }};
};

using FMapSearch = TGridSearch<FMapRules>;


FMapSearch SearchMap(const FMapMoveCosts & Costs, FMapSquare From)
{
    FMapSearch Search(Costs, From.ToIndex());

    // Original bug: a start in a row without any passable square finds nothing, not even the rows next to it.
    if(!Search.HasPassableSquare(From.Y))
    {
        return Search;
    }

    // Original bug: the top and the bottom row are never entered, unless the start is there.
    const int FirstRow = std::min<int>(From.Y, 1);
    const int LastRow = std::max<int>(From.Y, WORLD_HEIGHT - 2);

    EGridWayChange Change;
    do
    {
        Change = EGridWayChange::None;
        for(int Row = From.Y; Row <= LastRow; Row++)
        {
            Change = std::max(Change, Search.SearchRow(Row));
        }
        for(int Row = From.Y; Row >= FirstRow; Row--)
        {
            Change = std::max(Change, Search.SearchRow(Row));
        }
    }
    while(Change != EGridWayChange::None);
    return Search;
}


// The part of the map a computer player searches first. Left is greater than Right when it reaches over the edge.
struct FSearchBox
{
    int Left = 0;
    int Right = 0;
    int Top = 0;
    int Bottom = 0;     // can be below the map

    // Original bug: a box one column wide has all columns.
    bool HasColumn(int Column) const
    {
        return (Left < Right) ? ((Column >= Left) && (Column <= Right)) : ((Column >= Left) || (Column <= Right));
    }
};


// Start and target, and a quarter of their distance on each side.
FSearchBox MakeSearchBox(FMapSquare From, FMapSquare To)
{
    constexpr int MarginOverTheEdge = 5;

    const int West = std::min(From.X, To.X);
    const int East = std::max(From.X, To.X);
    const int North = std::min(From.Y, To.Y);
    const int South = std::max(From.Y, To.Y);

    FSearchBox Box;
    if(East - West > WORLD_WIDTH / 2)
    {
        Box.Left = East - MarginOverTheEdge;
        Box.Right = West + MarginOverTheEdge;
    }
    else
    {
        const int Margin = (East - West) / 4;
        Box.Left = (West - Margin + WORLD_WIDTH) % WORLD_WIDTH;
        Box.Right = (East + Margin) % WORLD_WIDTH;
    }
    const int Margin = (South - North) / 4;
    Box.Top = std::max(North - Margin, 0);
    Box.Bottom = South + Margin;
    return Box;
}


FMapMoveCosts BlockOutside(const FMapMoveCosts & Costs, const FSearchBox & Box)
{
    FMapMoveCosts Result;
    Result.fill(ImpassableMoveCost);
    for(int Row = Box.Top; (Row <= Box.Bottom) && (Row < WORLD_HEIGHT); Row++)
    {
        for(int Column = 0; Column < WORLD_WIDTH; Column++)
        {
            if(Box.HasColumn(Column))
            {
                const size_t Index = static_cast<size_t>((Row * WORLD_WIDTH) + Column);
                Result[Index] = Costs[Index];
            }
        }
    }
    return Result;
}


class FMapPathfinder final : public IMapPathfinder
{
public:
    FMapMoveCosts CombineMoveCosts(const FTerrainMoveCosts & Terrain, const FMoveAbilities & Abilities) const override;
    std::vector<FMapPathStep> FindPath(const FMapMoveCosts & Costs, FMapSquare From, FMapSquare To) const override;
    std::vector<FMapPathStep> FindPathNearby(const FMapMoveCosts & Costs, FMapSquare From, FMapSquare To) const override;
    std::array<bool, WORLD_SIZE> FindReachable(const FMapMoveCosts & Costs, FMapSquare From) const override;
};

} // namespace


FMapMoveCosts FMapPathfinder::CombineMoveCosts(const FTerrainMoveCosts & Terrain, const FMoveAbilities & Abilities) const
{
    FMapMoveCosts Costs;
    if(Abilities.bFlying)
    {
        std::transform(Terrain.Roads.begin(), Terrain.Roads.end(), Costs.begin(),
            [](bool bRoad) { return bRoad ? uint8_t{0} : FlyingCost; });
        return Costs;
    }
    if(Abilities.bSailing)
    {
        return Terrain.Sailing;
    }
    if(Abilities.bForester && Abilities.bMountaineer)
    {
        if(Abilities.bSwimming)
        {
            Costs.fill(PathfindingCost);
            return Costs;
        }
        std::transform(Terrain.Walking.begin(), Terrain.Walking.end(), Costs.begin(),
            [](uint8_t Cost) { return ((Cost == 0) || (Cost == ImpassableMoveCost)) ? Cost : PathfindingCost; });
        return Costs;
    }

    // Original bug: swimming is lost for foresters and mountaineers. The original also overwrites its map for swimming here.
    if(Abilities.bForester)
    {
        return Terrain.Forester;
    }
    if(Abilities.bMountaineer)
    {
        return Terrain.Mountaineer;
    }
    return Abilities.bSwimming ? Terrain.Swimming : Terrain.Walking;
}


std::vector<FMapPathStep> FMapPathfinder::FindPath(const FMapMoveCosts & Costs, FMapSquare From, FMapSquare To) const
{
    // Original bug: moving a stack in column 0 to the west by key asks for X = -1, and the index makes it the last square of the row above.
    if((From.ToIndex() >= WORLD_SIZE) || (To.ToIndex() >= WORLD_SIZE) || (Costs[To.ToIndex()] == ImpassableMoveCost))
    {
        return {};
    }
    return SearchMap(Costs, From).CollectPath<FMapPathStep>(To.ToIndex(),
        [&Costs](size_t Index) { return FMapPathStep{FMapSquare::FromIndex(Index), Costs[Index]}; });
}


std::vector<FMapPathStep> FMapPathfinder::FindPathNearby(const FMapMoveCosts & Costs, FMapSquare From, FMapSquare To) const
{
    std::vector<FMapPathStep> Path = FindPath(BlockOutside(Costs, MakeSearchBox(From, To)), From, To);
    return Path.empty() ? FindPath(Costs, From, To) : Path;
}


std::array<bool, WORLD_SIZE> FMapPathfinder::FindReachable(const FMapMoveCosts & Costs, FMapSquare From) const
{
    std::array<bool, WORLD_SIZE> Reachable{};
    if(From.ToIndex() < WORLD_SIZE)
    {
        const FMapSearch Search = SearchMap(Costs, From);
        for(size_t Index = 0; Index < Reachable.size(); Index++)
        {
            Reachable[Index] = Search.HasWayTo(Index);
        }
    }
    return Reachable;
}


std::unique_ptr<IMapPathfinder> CreateMapPathfinder()
{
    return std::make_unique<FMapPathfinder>();
}
