#ifndef UNITS_RANDOM_ITEM_H
#define UNITS_RANDOM_ITEM_H

#include "IItems.h"

class IRandom;

// An item with random powers, all of them points like attack or defense. Power and CostLimit as in IItems::CreateRandom().
FItemDesign RollItemDesign(int Power, int CostLimit, const FItemTables & Tables, const FSpellTable & Spells, IRandom & Random);

#endif // UNITS_RANDOM_ITEM_H
