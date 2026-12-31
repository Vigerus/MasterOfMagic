// The numbers of one town for old code, which knows towns by their slot in _CITIES. New code uses ITowns.
//
// The original corrects the farmers of a town when it is only asked, and the old code relies on it. The module does not, so it is done here:
// when there are more farmers and rebels than people, everybody becomes a farmer.
//
// The slot must be a town already: not the one behind the last, which is still being filled.

#ifndef GAME_OLD_GAME_TOWNS_H
#define GAME_OLD_GAME_TOWNS_H

#include <cstdint>

#include "ITowns.h"

struct s_CITY_QUEUE;

namespace OldGameBridge
{

void UpdateTown(int Slot);                      // what it earns, and its farmers
const FTown & GetTown(int Slot);
// Into the free slot behind the last town, for the windows of the old code. The game does not notice. Gives the slot.
int16_t ShowTown(const FTown & Town);
int16_t CountRebels(int Slot);                  // corrects its farmers
int16_t CountMinimumFarmers(int Slot);
int16_t GetMaximumPopulation(int Slot);
int16_t GetPopulationGrowth(int Slot);          // corrects its farmers, but only for Housing with more than one citizen
// Where a resource comes from: writes MaximumTownDetails numbers to Lines, in the order of the labels. For a town that is up to date.
void GetDetails(int Slot, ETownResource Resource, int16_t * Lines);
// Product: as in s_CITY::construction. It costs 0 when nothing is chosen yet.
int16_t GetCost(int Slot, int Product);
int16_t GetCostLeft(int Slot, int Product);     // after what the town has produced so far, never less than 0
int16_t GetCostToBuy(int Slot);                 // the current product, in gold

// What a town can produce. Queue: with its first QueuedCount products.
bool CanProduce(int Slot, int Product, const s_CITY_QUEUE & Queue, int QueuedCount);
bool HasLandFor(int Slot, int Building);

// Editing a queue: one of a window, or the one of a town. The product of the town does not follow.
bool AddToQueue(s_CITY_QUEUE & Queue, int Product);     // false: it is full
void RemoveFromQueue(s_CITY_QUEUE & Queue, int Place);  // not the last one
void ChangeLastInQueue(s_CITY_QUEUE & Queue);
void RemoveImpossible(s_CITY_QUEUE & Queue, int Slot);  // what the town can not produce

// The queue of a town, and its product, which is always the first one
void SetQueue(int Slot, const s_CITY_QUEUE & Queue);    // also what the town earns, as UpdateTown()
void SynchronizeQueue(int Slot);                        // when it is missing (old save, new town), or something else has changed the product
void DropImpossibleProducts(int Slot);                  // the town has lost buildings

// Buying and selling as the window does it. It has to look first: at the gold and the turns that are left, or at sold_building and CanSell().
void Buy(int Player, int Slot);                     // the current product. Player pays, also when he has too little, or when it is not his town
FSellAnswer CanSell(int Slot, int Building);        // does not say when one was sold in this turn already
void Sell(int Slot, int Building);                  // also what the town earns, as UpdateTown(), and that it has sold one in this turn

// The turn of all towns: people, outposts, products, the enchantments of each town after its work, and the messages about them for a person.
// Units can come, move out of a full town or be lost, and towns can disappear.
void GrowTowns();

// At the end of a turn, for all towns: forgets the buildings that were removed in it. The towns of the current player may sell one again.
void ForgetRemovedBuildings();

} // namespace OldGameBridge

#endif // GAME_OLD_GAME_TOWNS_H
