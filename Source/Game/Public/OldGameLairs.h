// The module World (so far only its lairs) for old code, which knows lairs by their index in _LAIRS.
//
// The lairs belong to the module, _LAIRS is a window onto it, for reading. Everything that changes a lair goes through these functions.

#ifndef GAME_OLD_GAME_LAIRS_H
#define GAME_OLD_GAME_LAIRS_H

#include <cstdint>

#include "ILairs.h"

namespace OldGameBridge
{

// The module, only for asking.
const ILairs & GetLairs();
// For tests: the module and the window are the same.
bool AreLairsInStep();

bool HasLair(int X, int Y, int Plane);
int16_t FindLairSlot(int X, int Y, int Plane);     // ST_UNDEFINED when there is none

// For a new game: towers and nodes must be on the map.
void GenerateLairs();

// The units of the player are on the square. A person gets the windows.
ELairResult EnterLair(int Slot, int PlayerIndex);

void AddRuins(FMapPosition Position, const std::vector<FLairGuards> & Guards, int Gold);

} // namespace OldGameBridge

#endif // GAME_OLD_GAME_LAIRS_H
