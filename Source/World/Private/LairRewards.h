#ifndef WORLD_LAIR_REWARDS_H
#define WORLD_LAIR_REWARDS_H

#include <optional>
#include <vector>

#include "ILairs.h"
#include "Retorts.h"

struct FWizard;

// Decides what a wizard gets from a cleared lair.
class FLairRewards
{
public:
    FLairRewards(IWizards & InWizards, IUnits & InUnits, IItems & InItems, ISpells & InSpells, IRandom & InRandom);

    // The wizard has books and retorts at once, because the next roll depends on them. Everything else is only chosen.
    // The lair changes when no book or retort is possible: it gets another item or more mana instead.
    FLairReward Roll(FLair & Lair, FWizardId Wizard);

private:
    std::vector<FSpecialReward> GiveSpecials(const FLair & Lair, FWizardId WizardId);
    int RollBookRealm(ELairType Type);
    std::optional<ERetort> RollRetort(const FWizard & Wizard, int Points);
    void ReplaceSpecials(FLair & Lair, FWizardId Wizard, FLairReward & Reward);
    std::optional<EUnitType> PickPrisoner(const FLair & Lair, FWizardId Wizard);

    IWizards & Wizards;
    IUnits & Units;
    IItems & Items;
    ISpells & Spells;
    IRandom & Random;
};

#endif // WORLD_LAIR_REWARDS_H
