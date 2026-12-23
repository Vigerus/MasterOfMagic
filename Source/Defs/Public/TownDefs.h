// Towns, buildings, city enchantments

#ifndef DEFS_TOWN_DEFS_H
#define DEFS_TOWN_DEFS_H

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

// Buildings, the same values as e_BUILDING_TYPE
#define NUM_BUILDINGS        36
#define NUM_BUILDINGS_MAGIC  7
#define NONE                 0x00
#define BARRACKS             0x03
#define ARMORY               0x04
#define FIGHTERS_GUILD       0x05
#define ARMORERS_GUILD       0x06
#define WAR_COLLEGE          0x07
#define SMITHY               0x08
#define STABLE               0x09
#define ANIMISTS_GUILD       0x0A
#define FANTASTIC_STABLE     0x0B
#define SHIPWRIGHT_GUILD     0x0C
#define SHIP_YARD            0x0D
#define MARITIME_GUILD       0x0E
#define SAWMILL              0x0F
#define LIBRARY              0x10
#define SAGES_GUILD          0x11
#define ORACLE               0x12
#define ALCHEMISTS_GUILD     0x13
#define UNIVERSITY           0x14
#define WIZARDS_GUILD        0x15
#define SHRINE               0x16
#define TEMPLE               0x17
#define PARTHENON            0x18
#define CATHEDRAL            0x19
#define MARKETPLACE          0x1A
#define BANK                 0x1B
#define MERCHANTS_GUILD      0x1C
#define GRANARY              0x1D
#define FARMERS_MARKET       0x1E
#define FORESTERS_GUILD      0x1F
#define BUILDERS_HALL        0x20
#define MECHANICIANS_GUILD   0x21
#define MINERS_GUILD         0x22
#define CITY_WALLS           0x23

enum e_BUILDING_TYPE
{
    bt_AUTOBUILD          =  -4,  /* AKA 0xFFFC */
    bt_INVALID            =  -1,
    bt_NONE               =   0,  /* MoO2  "No Building" */
    bt_TradeGoods         =   1,
    bt_Housing            =   2,
    bt_Barracks           =   3,  /* First Useable Building Type */
    bt_Armory             =   4,
    bt_FightersGuild      =   5,
    bt_ArmorersGuild      =   6,
    bt_WarCollege         =   7,
    bt_Smithy             =   8,
    bt_Stable             =   9,
    bt_AnimistsGuild      =  10,
    bt_FantasticStable    =  11,
    bt_ShipWrightsGuild   =  12,
    bt_ShipYard           =  13,
    bt_MaritimeGuild      =  14,
    bt_Sawmill            =  15,
    bt_Library            =  16,
    bt_SagesGuild         =  17,
    bt_Oracle             =  18,
    bt_AlchemistsGuild    =  19,
    bt_University         =  20,
    bt_WizardsGuild       =  21,
    bt_Shrine             =  22,
    bt_Temple             =  23,
    bt_Parthenon          =  24,
    bt_Cathedral          =  25,
    bt_Marketplace        =  26,
    bt_Bank               =  27,
    bt_MerchantsGuild     =  28,
    bt_Granary            =  29,
    bt_FarmersMarket      =  30,
    bt_ForestersGuild     =  31,
    bt_BuildersHall       =  32,
    bt_MechaniciansGuild  =  33,
    bt_MinersGuild        =  34,
    bt_CityWalls          =  35,
    bt_Repeat             =  99,  /* only as the last product of a city queue */
    bt_NUM_BUILDINGS      = 100,
    bt_Summoning_Circle   = 100,
    bt_Earth_Gate         = 101,
    bt_Stream_Of_Life     = 102,
    bt_Astral_Gate        = 103,
    bt_Fortress           = 104,
    bt_Dark_Rituals       = 105,
    bt_Altar_Of_Battle    = 106,  /* Last Useable Building Type */
    bt_MAX_THINGS         = 298   /* 100 buildings + 198 units*/
};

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
#define WALL_OF_FIRE           0x00
#define CHAOS_RIFT             0x01
#define DARK_RITUALS           0x02
#define EVIL_PRESENCE          0x03
#define CURSED_LANDS           0x04
#define PESTILENCE             0x05
#define CLOUD_OF_SHADOW        0x06
#define FAMINE                 0x07
#define FLYING_FORTRESS        0x08
#define NATURE_WARD            0x09
#define SORCERY_WARD           0x0A
#define CHAOS_WARD             0x0B
#define LIFE_WARD              0x0C
#define DEATH_WARD             0x0D
#define NATURES_EYE            0x0E
#define EARTH_GATE             0x0F
#define STREAM_OF_LIFE         0x10
#define GAIAS_BLESSING         0x11
#define INSPIRATIONS           0x12
#define PROSPERITY             0x13
#define ASTRAL_GATE            0x14
#define HEAVENLY_LIGHT         0x15
#define CONSECRATION           0x16
#define WALL_OF_DARKNESS       0x17
#define ALTAR_OF_BATTLE        0x18
#define NIGHTSHADE             0x19

#endif // DEFS_TOWN_DEFS_H
