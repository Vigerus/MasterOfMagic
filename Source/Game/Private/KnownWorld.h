// What the person at the screen knows about the towns and units of others: as they are where somebody of his looks, else as he saw them last.

#ifndef GAME_KNOWN_WORLD_H
#define GAME_KNOWN_WORLD_H

#include <cstdint>
#include <string>
#include <vector>

#include "TownMemory.h"
#include "UnitMemory.h"

// Whenever sight, towns or units have changed, and before others move
void Remember_What_Is_In_Sight();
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
    int16_t size = 0;
    std::string name;
    bool are_walls_replaced = false;        // the original asks for this instead of missing walls
    int16_t city_idx = -1;                  // -1: gone, but the person does not know it
};
std::vector<FTownOnMap> Get_Towns_On_Map(int16_t wp);

// Empty if the person can still tell what is there now
std::vector<FSeenUnit> Get_Remembered_Units(int16_t wx, int16_t wy, int16_t wp);
// Units that were seen and are out of sight now, one for each square. World coordinates of the upper left square.
void Draw_Seen_Units(int16_t screen_x, int16_t screen_y, int16_t map_grid_width, int16_t map_grid_height, int16_t world_grid_x, int16_t world_grid_y, int16_t wp);

#endif // GAME_KNOWN_WORLD_H
