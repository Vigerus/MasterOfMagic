#include "ISpells.h"

namespace
{

// Skeleton, the module is not started.
class FSpellSubsystem final : public ISpells
{
public:
    ESpell GetResearch(FWizardId) const override { return ESpell::None; }
    bool IsBanished(FWizardId) const override { return false; }
    std::optional<ESpell> RollReward(FWizardId, int) override { return std::nullopt; }
    void Learn(FWizardId, ESpell) override {}
    void GiveBook(FWizardId, int) override {}
    void Serialize(FArchive & Archive) override { Archive.Block("Spells", 1, [] {}); }
};

} // namespace


std::unique_ptr<ISpells> CreateSpells(const FSpellTable &, IWizards &, IRandom &)
{
    return std::make_unique<FSpellSubsystem>();
}
