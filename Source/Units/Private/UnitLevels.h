#ifndef UNITS_UNIT_LEVELS_H
#define UNITS_UNIT_LEVELS_H

struct FUnit;

// Each one raises the level by one.
struct FLevelBonuses
{
    bool bWarlord = false;
    bool bCrusade = false;
};

int GetExperienceForLevel(int Level);

// The level without bonuses. Cuts experience above the limit.
int UpdateBaseLevel(FUnit & Unit);

// Sets the level with Heroism and the bonuses. Heroism ends when the unit is elite without it.
void UpdateLevel(FUnit & Unit, const FLevelBonuses & Bonuses);

#endif // UNITS_UNIT_LEVELS_H
