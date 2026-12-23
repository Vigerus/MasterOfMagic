// Units: limits, orders, movement, abilities, enchantments

#ifndef DEFS_UNIT_DEFS_H
#define DEFS_UNIT_DEFS_H

#include "TownDefs.h"

// NUM_UNITS is the size of the unit table, MAX_UNIT_COUNT is how many a game can create
#define NUM_UNITS       1009
#define UNIT_COUNT_MAX  1009
#define MAX_UNIT_COUNT  1000

// Units and cities on the map share one index: units first, then cities
#define MAX_WHAT_COUNT  (MAX_UNIT_COUNT + MAX_CITY_COUNT)

// Limits
#define MAX_STACK                 9
#define NUM_RACES                 14
#define NUM_RACES_ARCANUS         9
#define NUM_RACES_MYRROR          5
#define NUM_UNIT_TYPES            198
#define NUM_UNIT_TYPE_NAMES       121
#define NUM_UNIT_ENCHANTMENTS     32
#define NUM_UNIT_ATTRIBUTES       15
#define NUM_UNIT_MUTATIONS        3
#define NUM_UNIT_VIEW_LIST_ITEMS  40

// Unit type ranges: heroes, normal, fantastic
#define FST_HERO  0
#define LST_HERO  34
#define FST_NORM  35   // Normal Unit
#define LST_NORM  153
#define FST_FANT  154  // Fantastic Unit
#define LST_FANT  192

// Experience levels
#define UNIT_LEVEL_MAX  8
#define UL_RECRUIT      0
#define UL_REGULAR      1
#define UL_VETERAN      2
#define UL_ELITE        3
#define UL_ULTRAELITE   4
#define UL_CHAMPION     5

enum e_WEAPON_QUALITY
{
    wq_Normal,
    wq_Magic,
    wq_Mithril,
    wq_Adamantium
};

// Orders
#define NO_ORDERS      0x00
#define PATROL         0x01
#define BUILD          0x02  // "BUILD", as in "Build Road"
#define GOTO           0x03
#define DONE           0x04
#define WAIT           0x05
#define CASTING        0x06
#define PURIFY         0x07
#define MELD           0x08
#define BUILD_OUTPOST  0x09  // ¿ "Build Outpost", like MoO1, rather than "Settle", for "Settlers" ?
#define WEIGHT_ANCHOR  0x0A
#define BOAT_RIDER     0x0B

enum e_UNIT_STATUS
{
    us_Ready          =   0,  /* 'MoM Demo': "NO ORDERS" */
    us_Patrol         =   1,
    us_BuildRoad      =   2,
    us_GOTO           =   3,    /* auto move to dst_wx,dst_wy */
    us_ReachedDest    =   4,  /* 'MoM Demo': "DONE"      */
    us_Wait           =   5,
    us_Casting        =   6,  /* 'MoM Demo': "CASTING"   */
    us_Unknown_7      =   7,  /* 'MoM Demo': "PURIFY"    */
    us_Purify         =   8,
    us_Meld           =   9,
    us_Settle         =  10,
    us_Ferry          =  11,    /* AI_Stacks_Ocean_Landmass_Orders() calls AI_Stacks_Order_Ferry() on boats */
    us_Unknown_12     =  12,
    us_Unknown_13     =  13,
    us_Unknown_14     =  14,
    us_Unknown_15     =  15,
    us_Move           =  16,    /* auto move to dst_wx,dst_wy */  /* AI_Stacks_Order_Attack_Target_Or_Goto_Destination() sets this for (Hostile) Site/Stack Target */
    us_Unknown_100    = 100,   //  64h  100d  01100100b
    us_PurifyDone     = 111    //  6Fh  111d  01101111b
};

// s_UNIT_TYPE.Move_Flags
#define MV_WALKING      0x00
#define MV_CAVALRY      0x01
#define MV_SAILING      0x02
#define MV_SWIMMING     0x04
#define MV_FLYING       0x08
#define MV_TELEPORT     0x10
#define MV_FORESTER     0x20
#define MV_MOUNTAINEER  0x40
#define MV_MERGING      0x80

// Movement flags
#define CAVALRY      0x0001
#define SAILING      0x0002
#define SWIMMING     0x0004
#define FLYING       0x0008
#define TELEPORTING  0x0010
#define FORESTER     0x0020
#define MOUNTAINEER  0x0040

// Movement mode indexes
#define MM_CAVALRY       0
#define MM_FORESTER      1
#define MM_MOUNTAINEER   2
#define MM_SWIMMING      3
#define MM_SAILING       4
#define MM_FLYING        5
#define MM_PLANARTRAVEL  6
#define MM_WALKING       7

#define OFS_CAVALRY       0
#define OFS_FORESTER      1
#define OFS_MOUNTAINEER   2
#define OFS_SWIMMING      3
#define OFS_SAILING       4
#define OFS_FLYING        5
#define OFS_PLANARTRAVEL  6
#define OFS_WALKING       7

// s_UNIT_TYPE.Attribs_1. Summon Demon 1 and 2 are a count
#define USA_IMMUNITY_FIRE       0x0001  // "Fire Immunity"
#define USA_IMMUNITY_STONING    0x0002  // "Stoning Immunity"
#define USA_IMMUNITY_MISSILES   0x0004  // "Immunity to Missiles"
#define USA_IMMUNITY_ILLUSION   0x0008  // "Immunity to Illusion"
#define USA_IMMUNITY_COLD       0x0010  // "Immunity to Cold"
#define USA_IMMUNITY_MAGIC      0x0020  // "Immunity to Spells"
#define USA_IMMUNITY_DEATH      0x0040  // "Immunity to Death Magic"
#define USA_IMMUNITY_POISON     0x0080  // "Poison Immunity"
#define USA_IMMUNITY_WEAPON     0x0100  // "Weapon Immunity"
#define USA_FLYING              0x0200
#define USA_LUCKY               0x0400  // "Luck"
#define USA_SUMMON_DEMON_1      0x0800  // "Creature Summoning"
#define USA_SUMMON_DEMON_2      0x1000  // "Creature Summoning"
#define USA_CASTER_20           0x2000  // "Spell Caster"
#define USA_CASTER_40           0x4000  // "Spell Caster"
#define USA_RACE_SPECIFIC_UNIT  0x8000

// s_UNIT_TYPE.Attribs_2
#define USA_HEALING     0x0001  // as if Spell Caster - Healing, Life, Common
#define USA_FIREBALL    0x0002  // as if Spell Caster - Fireball, Chaos, Uncommon
#define USA_DOOMBOLT    0x0004  // as if Spell Caster - Doom Bolt, Chaos, Rare
#define USA_IMMOLATION  0x0008  // as if has creature enchantment - Immolation, Chaos, Uncommon
#define USA_WEB         0x0010  // as if Spell Caster - Web, Nature, Common
#define USA_CAUSEFEAR   0x0020  // as if has creature enchantment - Cloak of Fear, Death, Common
#define USA_RESISTALL   0x0040  // ¿ as if has creature enchantment - Resist Elements, Nature, Common ?
#define USA_HOLYBONUS   0x0080  // Holy Weapon and High Prayer, Life, Very Rare

// s_UNIT_TYPE.Abilities
#define UA_FANTASTIC          0x0001
#define UA_LARGESHIELD        0x0002
#define UA_PLANARTRAVEL       0x0004
#define UA_WALLCRUSHER        0x0008
#define UA_HEALER             0x0010
#define UA_CREATEOUTPOST      0x0020
#define UA_INVISIBILITY       0x0040
#define UA_CREATEUNDEAD       0x0080
#define UA_LONGRANGE          0x0100
#define UA_LANDCORRUPTION     0x0200
#define UA_MELD               0x0400
#define UA_NONCORPOREAL       0x0800
#define UA_WINDWALKING        0x1000
#define UA_REGENERATION       0x2000
#define UA_PURIFY             0x4000
#define UA_NEGATEFIRSTSTRIKE  0x8000

// s_UNIT.mutations: Chaos Channels, undead, stasis
#define CC_ARMOR        0x04
#define CC_FLIGHT       0x08
#define CC_BREATH       0x10
#define UM_UNDEAD       0x20
#define C_STASISINIT    0x40
#define C_STASISLINGER  0x80

// s_UNIT.enchantments
#define UE_IMMOLATION       0x00000001
#define UE_GUARDIAN_WIND    0x00000002
#define UE_BERSERK          0x00000004
#define UE_CLOAK_OF_FEAR    0x00000008
#define UE_BLACK_CHANNELS   0x00000010
#define UE_WRAITH_FORM      0x00000020
#define UE_REGENERATION     0x00000040
#define UE_PATH_FINDING     0x00000080
#define UE_WATER_WALKING    0x00000100
#define UE_RESIST_ELEMENTS  0x00000200
#define UE_ELEMENTAL_ARMOR  0x00000400
#define UE_STONE_SKIN       0x00000800
#define UE_IRON_SKIN        0x00001000
#define UE_ENDURANCE        0x00002000
#define UE_SPELL_LOCK       0x00004000
#define UE_INVISIBILITY     0x00008000
#define UE_WIND_WALKING     0x00010000
#define UE_FLIGHT           0x00020000
#define UE_RESIST_MAGIC     0x00040000
#define UE_MAGIC_IMMUNITY   0x00080000
#define UE_FLAME_BLADE      0x00100000
#define UE_ELDRITCH_WEAPON  0x00200000
#define UE_TRUE_SIGHT       0x00400000
#define UE_HOLY_WEAPON      0x00800000
#define UE_HEROISM          0x01000000
#define UE_BLESS            0x02000000
#define UE_LION_HEART       0x04000000
#define UE_GIANT_STRENGTH   0x08000000
#define UE_PLANAR_TRAVEL    0x10000000
#define UE_HOLY_ARMOR       0x20000000
#define UE_RIGHTEOUSNESS    0x40000000
#define UE_INVULNERABILITY  0x80000000

#endif // DEFS_UNIT_DEFS_H
