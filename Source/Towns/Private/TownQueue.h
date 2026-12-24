// The queue of a town: products that get finished, and at the end what the town does afterwards

#ifndef TOWNS_TOWN_QUEUE_H
#define TOWNS_TOWN_QUEUE_H

#include <cstddef>
#include <functional>
#include <vector>

#include "TownData.h"

constexpr size_t MaximumQueueLength = 13;

// Queue: what is finished before the product
using FCanProduce = std::function<bool(const FProduct & Product, const std::vector<FProduct> & Queue)>;

// A building or a unit, so it is finished some day
bool CanFinish(const FProduct & Product);

bool IsValidQueue(const std::vector<FProduct> & Queue, const FCanProduce & CanProduce);

// For a town without a queue of its own
std::vector<FProduct> MakeQueue(const FProduct & Product, bool bRepeatsUnits);

// The first product is finished. A unit that is to be repeated stays.
void RemoveFinished(std::vector<FProduct> & Queue);
void RemoveFirst(std::vector<FProduct> & Queue);
// From the top, so that dropping a building also drops what needs it. Gives false when nothing had to go.
bool RemoveImpossible(std::vector<FProduct> & Queue, const FCanProduce & CanProduce);

#endif // TOWNS_TOWN_QUEUE_H
