#ifndef PATHFINDING_I_MAP_PATHFINDER_H
#define PATHFINDING_I_MAP_PATHFINDER_H

#include <array>
#include <cstdint>
#include <memory>
#include <vector>

#include "MapPosition.h"

// What it costs to enter each square of a plane, in half movement points. Index: FMapSquare::ToIndex()
using FMapMoveCosts = std::array<uint8_t, WORLD_SIZE>;
constexpr uint8_t ImpassableMoveCost = 255;

// The costs of one plane for each way of moving, made from terrain and roads.
struct FTerrainMoveCosts
{
    FMapMoveCosts Walking;
    FMapMoveCosts Forester;
    FMapMoveCosts Mountaineer;
    FMapMoveCosts Swimming;
    FMapMoveCosts Sailing;
    std::array<bool, WORLD_SIZE> Roads;     // flying over a road costs nothing
};

// How a group of units moves together, as Army_Movement_Modes() finds out.
struct FMoveAbilities
{
    bool bForester = false;
    bool bMountaineer = false;
    bool bSwimming = false;
    bool bSailing = false;
    bool bFlying = false;
};

struct FMapPathStep
{
    FMapSquare Square;
    int Cost = 0;           // to enter this square

    bool operator==(const FMapPathStep &) const = default;
};

// Finds paths on a plane. Knows no units: squares that are occupied are made impassable by the caller.
class IMapPathfinder
{
public:
    virtual ~IMapPathfinder() = default;

    virtual FMapMoveCosts CombineMoveCosts(const FTerrainMoveCosts & Terrain, const FMoveAbilities & Abilities) const = 0;

    // The cheapest path, without the start and with the target. Empty when there is none.
    // Diagonal steps cost the same as straight ones, and the plane wraps around from left to right.
    virtual std::vector<FMapPathStep> FindPath(const FMapMoveCosts & Costs, FMapSquare From, FMapSquare To) const = 0;

    // First looks only near the straight way, as the original does for its computer players. This can give a different, more expensive path.
    virtual std::vector<FMapPathStep> FindPathNearby(const FMapMoveCosts & Costs, FMapSquare From, FMapSquare To) const = 0;

    // True for every square that can be reached, without the start.
    virtual std::array<bool, WORLD_SIZE> FindReachable(const FMapMoveCosts & Costs, FMapSquare From) const = 0;
};

std::unique_ptr<IMapPathfinder> CreateMapPathfinder();

#endif // PATHFINDING_I_MAP_PATHFINDER_H
