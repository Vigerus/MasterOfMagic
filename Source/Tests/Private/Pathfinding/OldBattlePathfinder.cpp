#include "Pathfinding/OldBattlePathfinder.h"

#include <algorithm>
#include <cstddef>

#include "CMBTMVPT.h"
#include "Combat.h"

extern int16_t movement_path_grid_cell_count;

FOldBattlePathfinder::FOldBattlePathfinder()
    : OldCosts(_cmbt_movepath_cost_map)
    , OldTotalCosts(_cmbt_mvpth_c)
    , OldPathData(_cmbt_path_data)
    , OldPathX(_cmbt_mvpth_x)
    , OldPathY(_cmbt_mvpth_y)
{
    _cmbt_movepath_cost_map = Costs.data();
    _cmbt_mvpth_c = TotalCosts.data();
    _cmbt_path_data = PathData.data();
    _cmbt_mvpth_x = PathX.data();
    _cmbt_mvpth_y = PathY.data();
}


FOldBattlePathfinder::~FOldBattlePathfinder()
{
    _cmbt_movepath_cost_map = OldCosts;
    _cmbt_mvpth_c = OldTotalCosts;
    _cmbt_path_data = OldPathData;
    _cmbt_mvpth_x = OldPathX;
    _cmbt_mvpth_y = OldPathY;
}


std::vector<FBattlePathStep> FOldBattlePathfinder::FindPath(const FBattleMoveCosts & NewCosts, FBattleSquare From, FBattleSquare To)
{
    std::copy(NewCosts.begin(), NewCosts.end(), Costs.begin());
    Combat_Move_Path_Find(From.X, From.Y, To.X, To.Y);

    std::vector<FBattlePathStep> Path(static_cast<size_t>(movement_path_grid_cell_count));
    for(size_t Index = 0; Index < Path.size(); Index++)
    {
        Path[Index].Square = FBattleSquare{PathX[Index], PathY[Index]};
        Path[Index].TotalCost = TotalCosts[Path[Index].Square.ToIndex()];
    }
    return Path;
}


std::vector<FBattlePathStep> FOldBattlePathfinder::CollectPath(FBattleSquare To) const
{
    std::vector<FBattlePathStep> Path;
    for(size_t Index = To.ToIndex(); static_cast<size_t>(PathData[Index]) != Index; Index = static_cast<size_t>(PathData[Index]))
    {
        Path.push_back({FBattleSquare::FromIndex(Index), TotalCosts[Index]});
    }
    std::reverse(Path.begin(), Path.end());
    return Path;
}


std::array<bool, BattleSize> FOldBattlePathfinder::FindReachable(const FBattleMoveCosts & NewCosts, FBattleSquare From, int MovesLeft)
{
    std::copy(NewCosts.begin(), NewCosts.end(), Costs.begin());
    Combat_Move_Path_Valid(From.X, From.Y, static_cast<int16_t>(MovesLeft));

    std::array<bool, BattleSize> Reachable{};
    std::transform(PathData.begin(), PathData.end(), Reachable.begin(), [](int16_t Value) { return Value != 0; });
    return Reachable;
}
