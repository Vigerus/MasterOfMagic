#include "HeroCreation.h"

#include <algorithm>
#include <cassert>
#include <utility>

#include "HeroAbilities.h"
#include "HeroDefs.h"

// So many wizards get heroes, also when fewer play. Otherwise all random numbers after it change.
constexpr size_t RolledWizardCount = 5;


std::vector<FHeroRoster> RollHeroes(size_t WizardCount, const FUnitTypeTable & UnitTypes, const FHeroTypeTable & HeroTypes, IRandom & Random)
{
    assert((HeroTypes.size() == NUM_HERO_TYPES) && (UnitTypes.size() >= NUM_HERO_TYPES));

    std::vector<FHeroRoster> Rosters;
    for(size_t Wizard = 0; Wizard < std::max(WizardCount, RolledWizardCount); Wizard++)
    {
        std::vector<FHero> Heroes;
        for(size_t Index = 0; Index < HeroTypes.size(); Index++)
        {
            const FHeroTypeInfo & Info = HeroTypes[Index];
            FHero Hero;
            Hero.Type = static_cast<EUnitType>(Index);
            const FHeroTalents Talents = RollHeroTalents(Hero.Type, Info, UnitTypes[Index], Random);
            Hero.Abilities = Talents.Abilities;
            Hero.CastingSkill = Talents.CastingSkill;
            Hero.Spells = Info.Spells;
            Hero.Name = (Wizard < Info.Names.size()) ? Info.Names[Wizard] : "";
            Heroes.push_back(std::move(Hero));
        }
        if(Wizard < WizardCount)
        {
            Rosters.emplace_back(std::move(Heroes));
        }
    }
    return Rosters;
}
