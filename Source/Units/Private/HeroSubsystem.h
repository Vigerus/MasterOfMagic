#ifndef UNITS_HERO_SUBSYSTEM_H
#define UNITS_HERO_SUBSYSTEM_H

#include "IHeroes.h"

class FHeroSubsystem final : public IHeroes
{
public:
    FHeroSubsystem(const FUnitTypeTable & InUnitTypes, const FHeroTypeTable & InHeroTypes, const IWizards & InWizards, IRandom & InRandom)
        : UnitTypes(InUnitTypes)
        , HeroTypes(InHeroTypes)
        , Wizards(InWizards)
        , Random(InRandom)
    {
    }

    void Clear() override { AllHeroes.clear(); }
    void Roll() override;

    const FHero & Get(FWizardId Wizard, EUnitType Type) const override;
    void Set(FWizardId Wizard, EUnitType Type, const FHero & Hero) override;
    std::vector<EUnitType> GetDead(FWizardId Wizard) const override;
    std::optional<EUnitType> PickRandom(FWizardId Wizard, EClass Class, bool bIsFree, int Fame) override;

    void Serialize(FArchive & Archive) override;

private:
    struct FHeroesOfWizard
    {
        FWizardId Wizard;
        std::array<FHero, NUM_HERO_TYPES> Heroes;       // index: ToIndex(EUnitType)

        void Serialize(FArchive & Archive);
    };

    FHero RollHero(size_t WizardIndex, EUnitType Type);
    EUnitType RollType(EClass Class);
    bool WouldJoin(FWizardId Wizard, EUnitType Type, int Fame) const;
    const FHeroesOfWizard * Find(FWizardId Wizard) const;
    bool HasDuplicateWizards() const;

    const FUnitTypeTable & UnitTypes;
    const FHeroTypeTable & HeroTypes;
    const IWizards & Wizards;
    IRandom & Random;

    std::vector<FHeroesOfWizard> AllHeroes;
    const FHero UnknownHero;
};

#endif // UNITS_HERO_SUBSYSTEM_H
