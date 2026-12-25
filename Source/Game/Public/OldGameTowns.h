// The numbers of one town for old code, which knows towns by their slot in _CITIES. New code uses ITowns.
//
// The original corrects the farmers of a town when it is only asked, and the old code relies on it. The module does not, so it is done here:
// when there are more farmers and rebels than people, everybody becomes a farmer.
//
// The slot must be a town already: not the one behind the last, which is still being filled.

#ifndef GAME_OLD_GAME_TOWNS_H
#define GAME_OLD_GAME_TOWNS_H

#include <cstdint>

namespace OldGameBridge
{

void UpdateTown(int Slot);                      // what it earns, and its farmers
int16_t CountRebels(int Slot);                  // corrects its farmers
int16_t CountMinimumFarmers(int Slot);
int16_t GetMaximumPopulation(int Slot);
int16_t GetPopulationGrowth(int Slot);          // corrects its farmers, but only for Housing with more than one citizen

} // namespace OldGameBridge

#endif // GAME_OLD_GAME_TOWNS_H
