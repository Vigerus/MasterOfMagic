#ifndef UNITS_HERO_SUBSYSTEM_H
#define UNITS_HERO_SUBSYSTEM_H

#include "IHeroes.h"

// Skeleton, does nothing yet.
class FHeroSubsystem final : public IHeroes
{
public:
    void Roll() override {}
    const FHero & Get(FWizardId, EUnitType) const override { return Empty; }
    void Set(FWizardId, EUnitType, const FHero &) override {}
    std::vector<EUnitType> GetDead(FWizardId) const override { return {}; }
    std::optional<EUnitType> PickRandom(FWizardId, EClass, bool, int) override { return std::nullopt; }
    void Serialize(FArchive & Archive) override { Archive.Block("Heroes", 1, [] {}); }

private:
    FHero Empty;
};

#endif // UNITS_HERO_SUBSYSTEM_H
