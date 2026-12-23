#include "IBattles.h"

namespace
{

// Skeleton, the module is not started.
class FBattleSubsystem final : public IBattles
{
public:
    FMonsterBattleResult FightMonsters(FWizardId, FMapPosition, const std::vector<FMonsterGroup> &) override { return {}; }
};

} // namespace


std::unique_ptr<IBattles> CreateBattles(IWizards &, IUnits &, IRandom &)
{
    return std::make_unique<FBattleSubsystem>();
}
