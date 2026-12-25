#ifndef UNITS_HERO_CREATION_H
#define UNITS_HERO_CREATION_H

#include <cstddef>
#include <vector>

#include "HeroRoster.h"
#include "StaticData.h"

class IRandom;

// For a new game: the heroes of every wizard, in the order of the wizards, with their random abilities.
std::vector<FHeroRoster> RollHeroes(size_t WizardCount, const FUnitTypeTable & UnitTypes, const FHeroTypeTable & HeroTypes, IRandom & Random);

#endif // UNITS_HERO_CREATION_H
