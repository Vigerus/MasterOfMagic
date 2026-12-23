// Provisional: only what World and Wizards need so far.

#ifndef SPELLS_I_SPELLS_H
#define SPELLS_I_SPELLS_H

#include <memory>
#include <optional>

#include "GameIds.h"
#include "Spells.h"
#include "StaticData.h"

class IRandom;
class IWizards;

class ISpells
{
public:
    virtual ~ISpells() = default;

    virtual ESpell GetResearch(FWizardId Wizard) const = 0;

    // Defeated in the capital, and casting the Spell of Return.
    virtual bool IsBanished(FWizardId Wizard) const = 0;

    // A spell the wizard does not know, of this rarity (1 to 4) or a little better.
    virtual std::optional<ESpell> RollReward(FWizardId Wizard, int Rarity) = 0;

    // The wizard gets a spell without having to finish its research.
    virtual void Learn(FWizardId Wizard, ESpell Spell) = 0;

    // The wizard gets a book, and with it new spells to research.
    virtual void GiveBook(FWizardId Wizard, int Realm) = 0;

    virtual void Serialize(FArchive & Archive) = 0;
};

std::unique_ptr<ISpells> CreateSpells(const FSpellTable & Spells, IWizards & Wizards, IRandom & Random);

#endif // SPELLS_I_SPELLS_H
