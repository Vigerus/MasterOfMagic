// Which towns the person at the screen knows, and how they look for that person: as they are where somebody of his looks, else as he saw them last.

#ifndef GAME_KNOWN_TOWNS_H
#define GAME_KNOWN_TOWNS_H

#include <cstdint>
#include <vector>

#include "TownMemory.h"

// Whenever sight or towns have changed, and before others move
void Remember_Towns_In_Sight();
// For save games without a memory: all towns on explored squares, as they are now
void Remember_Explored_Towns();

// Only if it is out of sight. Do not keep the pointer.
const FSeenTown * Find_Remembered_Town(int16_t wx, int16_t wy, int16_t wp);

// What the maps show
struct FTownOnMap
{
    int16_t wx = 0;
    int16_t wy = 0;
    int16_t owner_idx = 0;
    int16_t population = 0;
    bool are_walls_replaced = false;        // the original asks for this instead of missing walls
    int16_t city_idx = -1;                  // -1: gone, but the person does not know it
};
std::vector<FTownOnMap> Get_Towns_On_Map(int16_t wp);

#endif // GAME_KNOWN_TOWNS_H
