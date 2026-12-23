#include "IMapPathfinder.h"

namespace
{

// Skeleton, finds nothing.
class FMapPathfinder final : public IMapPathfinder
{
public:
    FMapMoveCosts CombineMoveCosts(const FTerrainMoveCosts & Terrain, const FMoveAbilities &) const override { return Terrain.Walking; }
    std::vector<FMapPathStep> FindPath(const FMapMoveCosts &, FMapSquare, FMapSquare) const override { return {}; }
    std::vector<FMapPathStep> FindPathNearby(const FMapMoveCosts &, FMapSquare, FMapSquare) const override { return {}; }
    std::array<bool, WORLD_SIZE> FindReachable(const FMapMoveCosts &, FMapSquare) const override { return {}; }
};

} // namespace


std::unique_ptr<IMapPathfinder> CreateMapPathfinder()
{
    return std::make_unique<FMapPathfinder>();
}
