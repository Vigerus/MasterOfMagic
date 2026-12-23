#include "IDiplomacy.h"

namespace
{

// Skeleton, the module is not started.
class FDiplomacySubsystem final : public IDiplomacy
{
public:
    e_TREATY_TYPE GetTreaty(FWizardId, FWizardId) const override { return NO_TREATY; }
    void Serialize(FArchive & Archive) override { Archive.Block("Diplomacy", 1, [] {}); }
};

} // namespace


std::unique_ptr<IDiplomacy> CreateDiplomacy(IWizards &, IRandom &)
{
    return std::make_unique<FDiplomacySubsystem>();
}
