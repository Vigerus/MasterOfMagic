#include "Pathfinding/OldMapPathfinder.h"

#include <cstring>
#include <memory>

#include "MOM_DAT.h"
#include "MOX_DEF.h"

#include "MainScr.h"
#include "MovePath.h"
#include "UnitMove.h"
#include "WZD_o143.h"

namespace
{

// Longer than any path.
using FOldCoordinates = std::array<int8_t, WORLD_SIZE>;

constexpr size_t TerrainCostsSize = sizeof(s_MOVE_MODE_COST_MAPS) * NUM_PLANES;

int16_t ToOldFlag(bool bValue)
{
    return bValue ? ST_TRUE : ST_FALSE;
}

std::vector<FMapPathStep> MakePath(int Length, const FOldCoordinates & X, const FOldCoordinates & Y, const FOldCoordinates & Costs)
{
    std::vector<FMapPathStep> Path;
    for(size_t Index = 0; Index < static_cast<size_t>(Length); Index++)
    {
        Path.push_back({FMapSquare{X[Index], Y[Index]}, Costs[Index]});
    }
    return Path;
}

} // namespace


FMoveAbilities MakeAbilities(int Combination)
{
    FMoveAbilities Abilities;
    Abilities.bForester = (Combination & 1) != 0;
    Abilities.bMountaineer = (Combination & 2) != 0;
    Abilities.bSwimming = (Combination & 4) != 0;
    Abilities.bSailing = (Combination & 8) != 0;
    Abilities.bFlying = (Combination & 16) != 0;
    return Abilities;
}


FOldMapSearch::FOldMapSearch(const FMapMoveCosts & InCosts, FMapSquare From)
    : Costs(InCosts)
{
    const std::unique_ptr<s_MOVE_PATH> Search = std::make_unique<s_MOVE_PATH>();
    std::memcpy(Search->moves2, Costs.data(), Costs.size());

    // The search also sets this global, which must not point to a buffer that is gone.
    s_MOVE_PATH * const OldGlobal = movepath_cost_map;
    Move_Path_Find(From.X, From.Y, Search.get());
    movepath_cost_map = OldGlobal;

    for(size_t Index = 0; Index < Previous.size(); Index++)
    {
        Previous[Index] = static_cast<size_t>(Search->Reach_From[Index]);
    }
}


std::array<bool, WORLD_SIZE> FOldMapSearch::FindReachable() const
{
    std::array<bool, WORLD_SIZE> Reachable{};
    for(size_t Index = 0; Index < Reachable.size(); Index++)
    {
        Reachable[Index] = (Previous[Index] != Index);
    }
    return Reachable;
}


std::vector<FMapPathStep> FOldMapSearch::CollectPath(FMapSquare To) const
{
    std::vector<FMapPathStep> Path;
    for(size_t Index = To.ToIndex(); Previous[Index] != Index; Index = Previous[Index])
    {
        Path.insert(Path.begin(), FMapPathStep{FMapSquare::FromIndex(Index), Costs[Index]});
        if(Path.size() >= Previous.size())
        {
            return {};
        }
    }
    return Path;
}


FOldMapPathfinder::FOldMapPathfinder()
    : TerrainCosts(TerrainCostsSize)
{
    std::memcpy(TerrainCosts.data(), movement_mode_cost_maps, TerrainCosts.size());
}


void FOldMapPathfinder::RestoreTerrain()
{
    std::memcpy(movement_mode_cost_maps, TerrainCosts.data(), TerrainCosts.size());
}


std::vector<FMapPathStep> FOldMapPathfinder::FindPath(int PlayerIndex, const FMoveAbilities & Abilities, EPlane Plane,
    FMapSquare From, FMapSquare To)
{
    RestoreTerrain();
    _ai_move_path_table[0].src_wx = ST_UNDEFINED;   // no stored paths

    FOldCoordinates X{};
    FOldCoordinates Y{};
    FOldCoordinates Costs{};
    const int16_t Length = Make_Move_Path(ST_FALSE, ToOldFlag(Abilities.bForester), ToOldFlag(Abilities.bMountaineer),
        ToOldFlag(Abilities.bSwimming), ToOldFlag(Abilities.bSailing), ToOldFlag(Abilities.bFlying), From.X, From.Y, To.X, To.Y,
        static_cast<int16_t>(Plane), X.data(), Y.data(), Costs.data(), ST_TRUE, 8, 1, 1, static_cast<int16_t>(PlayerIndex));
    return MakePath(Length, X, Y, Costs);
}


FMapMoveCosts FOldMapPathfinder::MakeCosts(int PlayerIndex, const FMoveAbilities & Abilities, EPlane Plane, FMapSquare From, FMapSquare To)
{
    CombineMoveCosts(Abilities, Plane);
    Update_MovePathMap(movepath_cost_map->moves2, 1, 1, static_cast<int16_t>(Plane), static_cast<int16_t>(PlayerIndex),
        To.X, To.Y, From.X, From.Y);

    FMapMoveCosts Costs;
    std::memcpy(Costs.data(), movepath_cost_map->moves2, Costs.size());
    return Costs;
}


FMapMoveCosts FOldMapPathfinder::CombineMoveCosts(const FMoveAbilities & Abilities, EPlane Plane)
{
    RestoreTerrain();
    Init_MovePathMap(ST_FALSE, ToOldFlag(Abilities.bForester), ToOldFlag(Abilities.bMountaineer), ToOldFlag(Abilities.bSwimming),
        ToOldFlag(Abilities.bSailing), ToOldFlag(Abilities.bFlying), static_cast<int16_t>(Plane));

    FMapMoveCosts Costs;
    std::memcpy(Costs.data(), movepath_cost_map->moves2, Costs.size());
    RestoreTerrain();
    return Costs;
}


std::vector<FMapPathStep> FOldMapPathfinder::FindRoadPath(EPlane Plane, FMapSquare From, FMapSquare To)
{
    FOldCoordinates X{};
    FOldCoordinates Y{};
    const int16_t Length = OVL_GetRoadPath(From.X, From.Y, To.X, To.Y, static_cast<int16_t>(Plane), X.data(), Y.data());
    return MakePath(Length, X, Y, {});
}
