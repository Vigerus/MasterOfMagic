#ifndef PATHFINDING_I_BATTLE_PATHFINDER_H
#define PATHFINDING_I_BATTLE_PATHFINDER_H

#include <array>
#include <cstdint>
#include <memory>
#include <vector>

#include "BattleSquare.h"

// What it costs to enter each square of the battlefield, in half movement points, 255 is impassable. Index: FBattleSquare::ToIndex()
using FBattleMoveCosts = std::array<uint8_t, BattleSize>;

struct FBattlePathStep
{
    FBattleSquare Square;
    int TotalCost = 0;      // from the start to this square

    bool operator==(const FBattlePathStep &) const = default;
};

// Finds paths in a battle. Occupied squares are made impassable by the caller.
class IBattlePathfinder
{
public:
    virtual ~IBattlePathfinder() = default;

    // The cheapest path, without the start and with the target. Empty when there is none. A diagonal step costs 1 more.
    virtual std::vector<FBattlePathStep> FindPath(const FBattleMoveCosts & Costs, FBattleSquare From, FBattleSquare To) const = 0;

    // The squares a unit can still go to. The last step may cost more than is left. Diagonal steps cost the same as straight ones here.
    virtual std::array<bool, BattleSize> FindReachable(const FBattleMoveCosts & Costs, FBattleSquare From, int MovesLeft) const = 0;
};

std::unique_ptr<IBattlePathfinder> CreateBattlePathfinder();

#endif // PATHFINDING_I_BATTLE_PATHFINDER_H
