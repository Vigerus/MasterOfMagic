#ifndef UNITS_HERO_ABILITIES_H
#define UNITS_HERO_ABILITIES_H

#include <cstdint>

#include "StaticData.h"
#include "UnitTypes.h"

class IRandom;

struct FHeroTalents
{
    uint32_t Abilities = 0;         // HSA_
    int CastingSkill = 0;
};

// What this type of hero always has, and its random picks
FHeroTalents RollHeroTalents(EUnitType Type, const FHeroTypeInfo & HeroType, const FUnitTypeInfo & UnitType, IRandom & Random);

#endif // UNITS_HERO_ABILITIES_H
