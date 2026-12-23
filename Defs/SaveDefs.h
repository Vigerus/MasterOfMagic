// Record sizes in the save file, in bytes

#ifndef DEFS_SAVE_DEFS_H
#define DEFS_SAVE_DEFS_H

#define SAVEGAM_RECORD_SIZE                 123300
#define MOXSET_RECORD_SIZE                  466
#define CITY_RECORD_SIZE                    114
#define FORTRESS_RECORD_SIZE                4
#define HERO_RECORD_SIZE                    12
#define ITEM_RECORD_SIZE                    50
#define LAIR_RECORD_SIZE                    24
#define NODE_RECORD_SIZE                    48
#define STACK_RECORD_SIZE                   4
#define TOWER_RECORD_SIZE                   4
#define UNIT_RECORD_SIZE                    32
#define WIZARD_RECORD_SIZE                  1224
#define HERO_NAME_RECORD_SIZE               16
#define PLAYER_HEROES_RECORD_SIZE           35*HERO_RECORD_SIZE
#define WIZARDS_RECORD_SIZE                 6*WIZARD_RECORD_SIZE
#define WORLD_MAPS_RECORD_SIZE              2*2400*2
#define CONNECTIVITY_GRID_LAND_RECORD_SIZE  2*96
#define CONNECTIVITY_GRID_SEA_RECORD_SIZE   2*96
#define LANDMASSES_RECORD_SIZE              2*2400
#define NODES_RECORD_SIZE                   30*NODE_RECORD_SIZE
#define FORTRESSES_RECORD_SIZE              6*FORTRESS_RECORD_SIZE
#define TOWERS_RECORD_SIZE                  6*TOWER_RECORD_SIZE
#define LAIRS_RECORD_SIZE                   102*LAIR_RECORD_SIZE
#define ITEMS_RECORD_SIZE                   138*50
#define CITIES_RECORD_SIZE                  100*CITY_RECORD_SIZE
#define UNITS_RECORD_SIZE                   1009*UNIT_RECORD_SIZE
#define TERRAIN_SPECIALS_RECORD_SIZE        2*2400
#define UNEXPLORED_AREA_RECORD_SIZE         2*2400
#define MOVEMAPS_RECORD_SIZE                2*14400
#define EVENTS_TABLE_RECORD_SIZE            1*100
#define TERRAIN_FLAGS_RECORD_SIZE           2*2400
#define PREMADE_ITEMS_RECORD_SIZE           250*1
#define HERO_NAMES_RECORD_SIZE              35*HERO_NAME_RECORD_SIZE

#endif // DEFS_SAVE_DEFS_H
