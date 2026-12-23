// Sizes and positions on the 320x200 screen, in pixels unless noted

#ifndef DEFS_SCREEN_DEFS_H
#define DEFS_SCREEN_DEFS_H

#include "WorldDefs.h"

// Screen
#define SCREEN_WIDTH      320
#define SCREEN_HEIGHT     200
#define SCREEN_XMIN       0
#define SCREEN_YMIN       0
#define SCREEN_XMAX       319
#define SCREEN_YMAX       199
#define SCREEN_XMID       (SCREEN_WIDTH / 2)
#define SCREEN_YMID       (SCREEN_HEIGHT / 2)
#define SCREEN_XMID_168   168
#define SCREEN_YBOT_CMBT  168
#define OFF_SCREEN        500
#define CURSOR_WIDTH      16
#define CURSOR_HEIGHT     16

// Map squares and unit figures
#define SQUARE_WIDTH    20
#define SQUARE_HEIGHT   18
#define TILE_WIDTH      20
#define TILE_HEIGHT     18
#define STATFIG_WIDTH   18
#define STATFIG_HEIGHT  16

// Movement map size, in squares
#define MAP_WIDTH            12
#define MAP_HEIGHT           10
#define MAP_SIZE             120
#define MAP_WIDTH_HALF       6
#define MAP_HEIGHT_HALF      5
#define MMAP_WIDTH           12
#define MMAP_HEIGHT          10
#define MOVEMENT_MAP_WIDTH   12
#define MOVEMENT_MAP_HEIGHT  10
#define MAP_X_MIN            0
#define MAP_X_MAX            (MAP_WIDTH - 1)
#define MAP_Y_MIN            0
#define MAP_Y_MAX            (MAP_HEIGHT - 1)

// Movement map position
#define MAP_SCREEN_X              0
#define MAP_SCREEN_Y              20
#define MAP_SCREEN_X1             0
#define MAP_SCREEN_Y1             20
#define MAP_SCREEN_X2             239
#define MAP_SCREEN_Y2             199
#define MAP_SQUARE_SCREEN_X_MIN   0
#define MAP_SQUARE_SCREEN_X_MAX   (MAP_SCREEN_X + ((MAP_WIDTH - 1) * SQUARE_WIDTH))
#define MAP_SQUARE_SCREEN_Y_MIN   0
#define MAP_SQUARE_SCREEN_Y_MAX   (MAP_SCREEN_Y + ((MAP_HEIGHT - 1) * SQUARE_HEIGHT))
#define MOVEMENT_MAP_SCREEN_XMIN  0
#define MOVEMENT_MAP_SCREEN_YMIN  20
#define MOVEMENT_MAP_SCREEN_XMAX  240
#define MOVEMENT_MAP_SCREEN_YMAX  200
#define MOVEMENT_MAP_SCREEN_X     0
#define MOVEMENT_MAP_SCREEN_Y     20

// Reduced map size, in squares
#define RMAP_WIDTH          58
#define RMAP_HEIGHT         30
#define REDUCED_MAP_WIDTH   58
#define REDUCED_MAP_HEIGHT  30

// Reduced map position
#define REDUCED_MAP_SCREEN_X       251
#define REDUCED_MAP_SCREEN_Y       21
#define REDUCED_MAP_SQUARE_WIDTH   1
#define REDUCED_MAP_SQUARE_HEIGHT  1
#define REDUCED_MAP_X              251
#define REDUCED_MAP_Y              21
#define REDUCED_MAP_W              58
#define REDUCED_MAP_H              30

// Cartographer
#define CARTOGRAPHER_MAP_WIDTH   (WORLD_WIDTH  * 4)
#define CARTOGRAPHER_MAP_HEIGHT  (WORLD_HEIGHT * 4)

// City pictures on the map
#define CITY_PICTURE_OVERHANG         6  // a city picture starts this many pixels up and left of its map square
#define CITY_PICTURE_POPULATION_STEP  4  // population per city-picture frame: frame = (population - 1) / 4
#define MAX_CITY_PICTURE_FRAME        4  // the largest city-picture frame

// Army list
#define NUM_ARMY_LIST           6
#define NUM_HERO_PORTRAIT       6
#define ARMYLIST_REDUCED_MAP_X  86
#define ARMYLIST_REDUCED_MAP_Y  164
#define ARMYLIST_REDUCED_MAP_W  49
#define ARMYLIST_REDUCED_MAP_H  33

// City list
#define NUM_CITY_LIST           9
#define NUM_CITY_LIST_SCROLL    5
#define CITYLIST_REDUCED_MAP_X  42
#define CITYLIST_REDUCED_MAP_Y  162
#define CITYLIST_REDUCED_MAP_W  49
#define CITYLIST_REDUCED_MAP_H  33

// Item screen
#define ITEM_SCREEN_WIDTH             283
#define ITEM_SCREEN_HEIGHT            195
#define ITEM_SCREEN_OK_BUTTON_X       219
#define ITEM_SCREEN_OK_BUTTON_Y       175
#define ITEM_SCREEN_ALCHEMY_BUTTON_X  219
#define ITEM_SCREEN_ALCHEMY_BUTTON_Y  155
#define ITEM_SCREEN_ANVIL_X           9
#define ITEM_SCREEN_ANVIL_Y           155
#define ITEM_SCREEN_ANVIL_W           39
#define ITEM_SCREEN_ANVIL_H           34

// Magic screen
#define NUM_GEMS  4  // Magic Screen Wizard Gems

#endif // DEFS_SCREEN_DEFS_H
