// Which building needs which other one

#ifndef TOWNS_TOWN_BUILDINGS_H
#define TOWNS_TOWN_BUILDINGS_H

#include <array>

#include "ITowns.h"

bool HasAll(const FTown & Town, const std::array<EBuilding, 2> & Needed);

// Without the land, and always true for products that never finish.
bool HasBuildingsFor(const FTown & Town, const FProduct & Product, const FTownTables & Tables, const FUnitTypeTable & UnitTypes);
bool NeedsBuilding(const FProduct & Product, EBuilding Building, const FTownTables & Tables, const FUnitTypeTable & UnitTypes);

// Some building of the town stops the other one from going away.
bool IsNeeded(const FTown & Town, EBuilding Building, const FTownTables & Tables);
// The building that the original names as the reason. None when it finds none.
EBuilding FindReasonToKeep(const FTown & Town, EBuilding Building, const FTownTables & Tables);

void Construct(FTown & Town, EBuilding Building, const FTownTables & Tables);
void ForgetRemoved(FTown & Town, const FTownTables & Tables);

#endif // TOWNS_TOWN_BUILDINGS_H
