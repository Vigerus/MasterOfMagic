#include "ITowns.h"

namespace
{

// Skeleton, the module is not started.
class FTownSubsystem final : public ITowns
{
public:
    FTownTotals GetTotals(FWizardId) const override { return {}; }
    void Serialize(FArchive & Archive) override { Archive.Block("Towns", 1, [] {}); }
};

} // namespace


std::unique_ptr<ITowns> CreateTowns(IWizards &, FIdGenerator &)
{
    return std::make_unique<FTownSubsystem>();
}
