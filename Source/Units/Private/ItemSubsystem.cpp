#include "IItems.h"

namespace
{

// Skeleton, the module is not started.
class FItemSubsystem final : public IItems
{
public:
    FItemId CreateRandom(int, FWizardId, int) override { return {}; }
    void Serialize(FArchive & Archive) override { Archive.Block("Items", 1, [] {}); }
};

} // namespace


std::unique_ptr<IItems> CreateItems(IWizards &, IRandom &, FIdGenerator &)
{
    return std::make_unique<FItemSubsystem>();
}
