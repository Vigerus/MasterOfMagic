// The module Pathfinding for old code, which keeps its paths in arrays of its own.

#ifndef GAME_OLD_GAME_PATHFINDING_H
#define GAME_OLD_GAME_PATHFINDING_H

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "BattleSquare.h"
#include "IMapPathfinder.h"

namespace OldGameBridge
{

const IMapPathfinder & GetMapPathfinder();

// What the terrain costs a group with these abilities, without occupied squares.
FMapMoveCosts CombineMoveCosts(EPlane Plane, const FMoveAbilities & Abilities);

// Returns the number of steps. Costs can be null.
int16_t CopyPath(const std::vector<FMapPathStep> & Path, int8_t * X, int8_t * Y, int8_t * Costs);

// Only roads can be passed, for finding out which towns are connected.
FMapMoveCosts MakeRoadCosts(EPlane Plane);

// How many steps _cmbt_mvpth_x and _cmbt_mvpth_y have room for: more than the longest detour, one in rows through the whole battlefield.
constexpr size_t MaxBattlePathLength = 252;

// Over the costs in _cmbt_movepath_cost_map. A path that is longer than MaxBattlePathLength ends there. The path is then in _cmbt_mvpth_x, _cmbt_mvpth_y, movement_path_grid_cell_count,
// and its costs in _cmbt_mvpth_c.
void FindBattlePath(int FromX, int FromY, int ToX, int ToY);

// The squares a unit can still go to, over the same costs
std::array<bool, BattleSize> FindReachableBattleSquares(int FromX, int FromY, int MovesLeft);

} // namespace OldGameBridge

#endif // GAME_OLD_GAME_PATHFINDING_H
