#include "UnitLevels.h"

#include <algorithm>
#include <array>
#include <cstddef>

#include "IUnits.h"

namespace
{

constexpr std::array LevelExperience = {0, 20, 60, 120, 200, 300, 450, 600, 1000};
static_assert(LevelExperience.size() == UNIT_LEVEL_MAX + 1);


// Fantastic creatures learn nothing.
bool CanLearn(const FUnit & Unit)
{
    return Unit.Type < EUnitType::MagicSpirit;
}

} // namespace


int GetExperienceForLevel(int Level)
{
    return LevelExperience[static_cast<size_t>(std::clamp(Level, 0, UNIT_LEVEL_MAX))];
}


int UpdateBaseLevel(FUnit & Unit)
{
    int Level = Unit.Level;
    if(CanLearn(Unit))
    {
        const int HighestLevel = Unit.Hero ? UNIT_LEVEL_MAX : UL_ELITE;
        Unit.Experience = std::min(Unit.Experience, GetExperienceForLevel(HighestLevel));
        for(int Reached = 0; (Reached <= HighestLevel) && (Unit.Experience >= GetExperienceForLevel(Reached)); Reached++)
        {
            Level = Reached;
        }
    }
    return std::min(Level, UNIT_LEVEL_MAX);
}


void UpdateLevel(FUnit & Unit, const FLevelBonuses & Bonuses)
{
    int Level = UpdateBaseLevel(Unit);
    if(CanLearn(Unit))
    {
        if(Level >= UL_ELITE)
        {
            Unit.Enchantments &= ~static_cast<uint32_t>(UE_HEROISM);
        }
        if((Unit.Enchantments & UE_HEROISM) != 0)
        {
            Level = UL_ELITE;
        }
        const bool bIsUndead = (Unit.Mutations & UM_UNDEAD) != 0;
        Level += Bonuses.bWarlord ? 1 : 0;
        Level += (Bonuses.bCrusade && !bIsUndead) ? 1 : 0;
    }
    Unit.Level = std::min(Level, UNIT_LEVEL_MAX);
}
