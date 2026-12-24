#ifndef UNITS_ITEM_CALCULATION_H
#define UNITS_ITEM_CALCULATION_H

#include "IItems.h"

// See IItems::Calculate()
FItem CalculateItem(const FItemDesign & Design, const FItemTables & Tables, const FSpellTable & Spells);

#endif // UNITS_ITEM_CALCULATION_H
