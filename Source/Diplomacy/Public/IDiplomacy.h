// Provisional: nobody needs more so far. Offers between people have to be stored until the other one's turn, see ARCHITECTURE.md, Hotseat.

#ifndef DIPLOMACY_I_DIPLOMACY_H
#define DIPLOMACY_I_DIPLOMACY_H

#include <memory>

#include "DiplomacyDefs.h"
#include "GameIds.h"

class IRandom;
class IWizards;

class IDiplomacy
{
public:
    virtual ~IDiplomacy() = default;

    virtual e_TREATY_TYPE GetTreaty(FWizardId Wizard, FWizardId Other) const = 0;

    virtual void Serialize(FArchive & Archive) = 0;
};

std::unique_ptr<IDiplomacy> CreateDiplomacy(IWizards & Wizards, IRandom & Random);

#endif // DIPLOMACY_I_DIPLOMACY_H
