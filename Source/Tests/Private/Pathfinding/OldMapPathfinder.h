// The pathfinding of the old code on the world map, for tests that compare.

#ifndef TESTS_OLD_MAP_PATHFINDER_H
#define TESTS_OLD_MAP_PATHFINDER_H

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "IMapPathfinder.h"

// Every combination, one per bit.
constexpr int AbilityCombinationCount = 32;
FMoveAbilities MakeAbilities(int Combination);

// The search alone, on any costs. Needs no game.
class FOldMapSearch
{
public:
    FOldMapSearch(const FMapMoveCosts & Costs, FMapSquare From);

    std::array<bool, WORLD_SIZE> FindReachable() const;

    // Follows the way back, as every user of the old search does. Empty when it leads in a circle, where they never come back.
    std::vector<FMapPathStep> CollectPath(FMapSquare To) const;

private:
    FMapMoveCosts Costs;
    std::array<size_t, WORLD_SIZE> Previous{};
};

// The functions the old game uses, on its current world.
class FOldMapPathfinder
{
public:
    // Keeps the cost maps of the terrain, as the old code damages them.
    FOldMapPathfinder();

    // Make_Move_Path() for a stack of one unit. A computer player searches nearby first, player 0 does not.
    std::vector<FMapPathStep> FindPath(int PlayerIndex, const FMoveAbilities & Abilities, EPlane Plane, FMapSquare From, FMapSquare To);

    // The costs that search uses, with occupied squares.
    FMapMoveCosts MakeCosts(int PlayerIndex, const FMoveAbilities & Abilities, EPlane Plane, FMapSquare From, FMapSquare To);

    // Without occupied squares.
    FMapMoveCosts CombineMoveCosts(const FMoveAbilities & Abilities, EPlane Plane);

    // OVL_GetRoadPath(). It gives no costs, so they are 0.
    std::vector<FMapPathStep> FindRoadPath(EPlane Plane, FMapSquare From, FMapSquare To);

private:
    void RestoreTerrain();

    std::vector<uint8_t> TerrainCosts;
};

#endif // TESTS_OLD_MAP_PATHFINDER_H
