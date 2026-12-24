#ifndef UNITS_RANDOM_ITEM_H
#define UNITS_RANDOM_ITEM_H

#include <optional>

#include "IItems.h"

class IRandom;

// An item with random powers, all of them points like attack or defense. Power and CostLimit as in IItems::CreateRandom().
// bCanHaveFour: four powers instead of three, or none to let the type decide
FItemDesign RollItemDesign(int Power, int CostLimit, const FItemTables & Tables, const FSpellTable & Spells, IRandom & Random,
    std::optional<bool> bCanHaveFour);

#endif // UNITS_RANDOM_ITEM_H
