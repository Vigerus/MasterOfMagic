// The battle pathfinding of the old code, on buffers of the test.

#ifndef TESTS_OLD_BATTLE_PATHFINDER_H
#define TESTS_OLD_BATTLE_PATHFINDER_H

#include <array>
#include <cstdint>
#include <vector>

#include "IBattlePathfinder.h"

class FOldBattlePathfinder
{
public:
    FOldBattlePathfinder();
    ~FOldBattlePathfinder();
    FOldBattlePathfinder(const FOldBattlePathfinder &) = delete;
    FOldBattlePathfinder & operator=(const FOldBattlePathfinder &) = delete;

    std::vector<FBattlePathStep> FindPath(const FBattleMoveCosts & Costs, FBattleSquare From, FBattleSquare To);
    // The path to another square, from the last FindPath(). The search is the same for every target.
    std::vector<FBattlePathStep> CollectPath(FBattleSquare To) const;

    std::array<bool, BattleSize> FindReachable(const FBattleMoveCosts & Costs, FBattleSquare From, int MovesLeft);

private:
    // The old search writes the path over the costs, two bytes per step. In the game the buffers of the path have only 30 entries.
    alignas(int16_t) std::array<uint8_t, BattleSize * 2> Costs{};
    std::array<uint8_t, BattleSize> TotalCosts{};
    std::array<int16_t, BattleSize> PathData{};
    std::array<int16_t, BattleSize> PathX{};
    std::array<int16_t, BattleSize> PathY{};

    uint8_t * OldCosts;
    uint8_t * OldTotalCosts;
    int16_t * OldPathData;
    int16_t * OldPathX;
    int16_t * OldPathY;
};

#endif // TESTS_OLD_BATTLE_PATHFINDER_H
