// Editing the queue of a town: products that get finished, and at the end what the town does afterwards.
// Whether the town can produce them is another question: ITowns::CanProduce(), and ITowns::SetQueue() checks it all.

#ifndef TOWNS_TOWN_QUEUE_H
#define TOWNS_TOWN_QUEUE_H

#include <cstddef>
#include <functional>
#include <vector>

#include "TownData.h"

constexpr size_t MaximumQueueLength = 13;

// Queue: what is finished before the product
using FCanProduce = std::function<bool(const FProduct & Product, const std::vector<FProduct> & Queue)>;

// Before the last one. Gives false when the queue is full, which has at least a last one.
bool AddProduct(std::vector<FProduct> & Queue, const FProduct & Product);
// The last one stays: it is changed, not removed.
void RemoveProduct(std::vector<FProduct> & Queue, size_t Index);
// Trade Goods, Housing, and after a unit Repeat, in turn
void ChangeLast(std::vector<FProduct> & Queue);
// From the top, so that dropping a building also drops what needs it. Gives false when nothing had to go.
bool RemoveImpossible(std::vector<FProduct> & Queue, const FCanProduce & CanProduce);

#endif // TOWNS_TOWN_QUEUE_H
