#include "IUnits.h"

namespace
{

// Skeleton, the module is not started.
class FUnitSubsystem final : public IUnits
{
public:
    FArmyTotals GetTotals(FWizardId) const override { return {}; }
    int CountAt(FMapPosition, FWizardId) const override { return 0; }
    bool HasFreeHeroSlot(FWizardId) const override { return false; }
    std::optional<EUnitType> PickPrisoner(FWizardId) override { return std::nullopt; }
    void AddPrisoner(FWizardId, EUnitType, FMapPosition) override {}
    void Serialize(FArchive & Archive) override { Archive.Block("Units", 1, [] {}); }
};

} // namespace


std::unique_ptr<IUnits> CreateUnits(IWizards &, IRandom &, FIdGenerator &)
{
    return std::make_unique<FUnitSubsystem>();
}
