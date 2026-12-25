#include "OldGamePathfinding.h"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstring>

#include "IBattlePathfinder.h"
#include "ISession.h"
#include "MOM_DAT.h"
#include "MOX_DAT.h"

#include "Combat.h"
#include "OldGameBridge.h"
#include "OldGameBridgeHelpers.h"
#include "Terrain.h"

extern int16_t movement_path_grid_cell_count;

using namespace OldGameBridge;

namespace
{

constexpr uint8_t ImpassableBattleCost = 255;

FBattleMoveCosts ReadBattleCosts()
{
    FBattleMoveCosts Costs;
    std::memcpy(Costs.data(), _cmbt_movepath_cost_map, Costs.size());
    return Costs;
}

FBattleSquare ToBattleSquare(int X, int Y)
{
    return FBattleSquare{static_cast<int16_t>(X), static_cast<int16_t>(Y)};
}

// Original bug: a forester or mountaineer who swims does not get the better of both costs. Instead they are written into the map for
// swimmers, compared as signed numbers, so squares that are impassable for the other become impassable for all swimmers, for good.
void DamageSwimmingCosts(EPlane Plane, const FMoveAbilities & Abilities)
{
    s_MOVE_MODE_COST_MAPS & Maps = movement_mode_cost_maps[static_cast<size_t>(Plane)];
    const int8_t * Costs = Abilities.bForester ? Maps.forester.moves2 : Maps.mountaineer.moves2;
    int8_t * Swimming = Maps.swimming.moves2;
    std::transform(Swimming, Swimming + WORLD_SIZE, Costs, Swimming, [](int8_t Left, int8_t Right) { return (Right < Left) ? Right : Left; });
}

} // namespace


const IMapPathfinder & OldGameBridge::GetMapPathfinder()
{
    return GetSession().GetMapPathfinder();
}


FMapMoveCosts OldGameBridge::CombineMoveCosts(EPlane Plane, const FMoveAbilities & Abilities)
{
    const FMapMoveCosts Costs = GetMapPathfinder().CombineMoveCosts(ReadTerrainMoveCosts(Plane), Abilities);
    if(Abilities.bSwimming && !Abilities.bFlying && !Abilities.bSailing && (Abilities.bForester != Abilities.bMountaineer))
    {
        DamageSwimmingCosts(Plane, Abilities);
    }
    return Costs;
}


int16_t OldGameBridge::CopyPath(const std::vector<FMapPathStep> & Path, int8_t * X, int8_t * Y, int8_t * Costs)
{
    for(size_t Index = 0; Index < Path.size(); Index++)
    {
        X[Index] = static_cast<int8_t>(Path[Index].Square.X);
        Y[Index] = static_cast<int8_t>(Path[Index].Square.Y);
        if(Costs != nullptr)
        {
            Costs[Index] = static_cast<int8_t>(Path[Index].Cost);
        }
    }
    return static_cast<int16_t>(Path.size());
}


FMapMoveCosts OldGameBridge::MakeRoadCosts(EPlane Plane)
{
    FMapMoveCosts Costs;
    const uint8_t * Flags = _map_square_flags + (static_cast<size_t>(Plane) * WORLD_SIZE);
    std::transform(Flags, Flags + WORLD_SIZE, Costs.begin(), [](uint8_t Flag) { return ((Flag & MSF_ROAD) != 0) ? uint8_t{1} : ImpassableMoveCost; });
    return Costs;
}


void OldGameBridge::FindBattlePath(int FromX, int FromY, int ToX, int ToY)
{
    const FBattleSquare From = ToBattleSquare(FromX, FromY);
    std::vector<FBattlePathStep> Path = GetSession().GetBattlePathfinder().FindPath(ReadBattleCosts(), From, ToBattleSquare(ToX, ToY));
    if(Path.size() > MaxBattlePathLength)
    {
        Path.resize(MaxBattlePathLength);
    }

    movement_path_grid_cell_count = static_cast<int16_t>(Path.size());
    if(Path.empty())
    {
        return;
    }

    std::fill_n(_cmbt_mvpth_c, BattleSize, ImpassableBattleCost);
    _cmbt_mvpth_c[From.ToIndex()] = 0;
    for(size_t Index = 0; Index < Path.size(); Index++)
    {
        _cmbt_mvpth_x[Index] = Path[Index].Square.X;
        _cmbt_mvpth_y[Index] = Path[Index].Square.Y;
        _cmbt_mvpth_c[Path[Index].Square.ToIndex()] = static_cast<uint8_t>(Path[Index].TotalCost);
    }

    // Original bug: the path is put together in the memory of the costs, two bytes per step from the target on, and Do_Auto_Unit_Turn()
    // searches again on what is left.
    int16_t * Reversed = reinterpret_cast<int16_t *>(_cmbt_movepath_cost_map);
    for(size_t Index = 0; (Index < Path.size()) && (Index < BattleSize / sizeof(int16_t)); Index++)
    {
        Reversed[Index] = static_cast<int16_t>(Path[Path.size() - 1 - Index].Square.ToIndex());
    }
}


std::array<bool, BattleSize> OldGameBridge::FindReachableBattleSquares(int FromX, int FromY, int MovesLeft)
{
    return GetSession().GetBattlePathfinder().FindReachable(ReadBattleCosts(), ToBattleSquare(FromX, FromY), MovesLeft);
}
