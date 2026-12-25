#ifndef UNITS_HERO_UTILS_H
#define UNITS_HERO_UTILS_H

#include <array>
#include <optional>
#include <span>

#include "HeroDefs.h"
#include "HeroRoster.h"
#include "StaticData.h"

class IRandom;
struct FWizard;

enum class EHeroClass
{
    Any,
    Hero,
    Champion
};

namespace HeroUtils
{

// One of the candidates who would join this wizard. Fame: decides who comes. None: he is free of charge, and anyone may come.
std::optional<EUnitType> PickRandom(std::span<const FHero> Candidates, EHeroClass Class, const FWizard & Wizard, std::optional<int> Fame,
    const FUnitTypeTable & UnitTypes, IRandom & Random);

// ist_
std::array<int, NUM_HERO_ITEM_SLOTS> GetItemSlots(int HeroType);

} // namespace HeroUtils

#endif // UNITS_HERO_UTILS_H
