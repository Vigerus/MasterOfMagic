#include "IBattlePathfinder.h"

namespace
{

// Skeleton, finds nothing.
class FBattlePathfinder final : public IBattlePathfinder
{
public:
    std::vector<FBattlePathStep> FindPath(const FBattleMoveCosts &, FBattleSquare, FBattleSquare) const override { return {}; }
    std::array<bool, BattleSize> FindReachable(const FBattleMoveCosts &, FBattleSquare, int) const override { return {}; }
};

} // namespace


std::unique_ptr<IBattlePathfinder> CreateBattlePathfinder()
{
    return std::make_unique<FBattlePathfinder>();
}
