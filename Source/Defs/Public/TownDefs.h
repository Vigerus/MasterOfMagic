// Towns, buildings, city enchantments

#ifndef DEFS_TOWN_DEFS_H
#define DEFS_TOWN_DEFS_H

#include "Buildings.h"
#include "CityEnchantments.h"

// Limits
#define NUM_CITIES                          100
#define CITY_COUNT_MAX                      100
#define MAX_CITY_COUNT                      100
#define MAX_CITY_POPULATION                 25
#define MAX_CITY_POPULATION_NEUTRAL_PLAYER  8                                   // NOTE: *should* be ((_difficulty + 1) * 2))  (({0,1,2,3} + 1) * 2) = {2,4,6,8}
#define MAX_CITY_SIZE                       5
#define MIN_HOME_POP                        7
#define CITY_AREA_WIDTH                     5
#define CITY_AREA_HEIGHT                    5
#define CITY_AREA_SIZE                      CITY_AREA_WIDTH * CITY_AREA_HEIGHT

// Buildings
#define NUM_BUILDINGS        36
#define NUM_BUILDINGS_MAGIC  7

static_assert(ToIndex(EBuilding::Count) == NUM_BUILDINGS);

enum e_BUILDING_TYPE_PREREQUISITE
{
    btp_BREQ_Forest = 101, /* ¿ ? */
    btp_BREQ_Grass  = 104, /* ¿ ? */
    btp_BREQ_Water  = 110, /* ¿ ? */
    btp_BREQ_Hill   = 200  /* ¿ ? */
};

enum e_BUILDING_STATUS
{
    bs_NotBuilt  = -1,
    bs_Replaced  =  0,
    bs_Built     =  1,
    bs_Removed   =  2   // Sold or Destroyed
};

enum e_BUILDING_SHAPE
{
    bp_2x2 = 0,
    bp_2x3 = 1,
    bp_3x2 = 2,
    bp_3x3 = 3,
    bp_Fortress
};

// City enchantments
#define NUM_CITY_ENCHANTMENTS  26

static_assert(ToIndex(ECityEnchantment::Count) == NUM_CITY_ENCHANTMENTS);

#endif // DEFS_TOWN_DEFS_H
