#include "WizardSubsystem.h"

#include <cassert>

void FWizard::Serialize(FArchive & Archive)
{
    Archive << Id << Name << Portrait << Banner;
    Archive << Books << Retorts << Spells;
    Archive << Gold << Mana << Fame << TaxRate;
    Archive << Power << Shares << Volcanoes;
    Archive << SkillPoints << NominalSkill << SkillLeft;
    Archive.Require(Id.IsValid());
}


FWizardId FWizardSubsystem::Add(const FWizard & Wizard)
{
    Wizards.push_back(Wizard);
    Wizards.back().Id = Ids.Create<FWizardId>();
    return Wizards.back().Id;
}


std::vector<FWizardId> FWizardSubsystem::GetAll() const
{
    std::vector<FWizardId> Result;
    for(const FWizard & Wizard : Wizards)
    {
        Result.push_back(Wizard.Id);
    }
    return Result;
}


const FWizard & FWizardSubsystem::Get(FWizardId Wizard) const
{
    for(const FWizard & Candidate : Wizards)
    {
        if(Candidate.Id == Wizard)
        {
            return Candidate;
        }
    }
    assert(false && "no wizard with this ID");
    static const FWizard Nobody;
    return Nobody;
}


void FWizardSubsystem::Serialize(FArchive & Archive)
{
    Archive.Block("Wizards", 1, [&] { Archive << Wizards; });
}


std::unique_ptr<IWizards> CreateWizards(const FSpellTable &, FIdGenerator & Ids)
{
    return std::make_unique<FWizardSubsystem>(Ids);
}
