#ifndef BATTLE_MOVEMENT_RULES_H
#define BATTLE_MOVEMENT_RULES_H

#include <array>
#include <cstddef>
#include <vector>

#include "BattleTables.h"
#include "IBattlePathfinder.h"

class IRandom;

struct FBattleMove
{
    std::vector<FBattleSquare> Path;    // without the start
    FDamage FireDamage;                 // from a Wall of Fire on the way
    bool bTeleported = false;
};

// Units are given by their index in FBattleState::Units.
namespace MovementRules
{

FBattleMoveCosts GetCosts(const FBattleState & State, size_t Unit);
// Where it can go with the moves it has left. The last step may cost more than that.
std::array<bool, BattleSize> GetReachable(const FBattleState & State, size_t Unit, const IBattlePathfinder & Pathfinder);
// To a reachable square. It may die on the way.
FBattleMove Move(FBattleState & State, size_t Unit, FBattleSquare Target, const IBattlePathfinder & Pathfinder, const FBattleTables & Tables, IRandom & Random);

} // namespace MovementRules

#endif // BATTLE_MOVEMENT_RULES_H
