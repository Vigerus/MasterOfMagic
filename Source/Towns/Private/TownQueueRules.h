// What only the module does with a queue

#ifndef TOWNS_TOWN_QUEUE_RULES_H
#define TOWNS_TOWN_QUEUE_RULES_H

#include <vector>

#include "TownQueue.h"

// A building or a unit, so it is finished some day
bool CanFinish(const FProduct & Product);

bool IsValidQueue(const std::vector<FProduct> & Queue, const FCanProduce & CanProduce);

// For a town without a queue of its own
std::vector<FProduct> MakeQueue(const FProduct & Product, bool bRepeatsUnits);

// The first product is finished. A unit that is to be repeated stays.
void RemoveFinished(std::vector<FProduct> & Queue);
void RemoveFirst(std::vector<FProduct> & Queue);

#endif // TOWNS_TOWN_QUEUE_RULES_H
