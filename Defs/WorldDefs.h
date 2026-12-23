// World map, terrain, nodes, lairs, towers

#ifndef DEFS_WORLD_DEFS_H
#define DEFS_WORLD_DEFS_H

// Planes
#define NUM_PLANES     2
#define ARCANUS_PLANE  0
#define MYRROR_PLANE   1

// World size, in squares
#define WORLD_WIDTH              60
#define WORLD_HEIGHT             40
#define _MAP_MAX_X               60
#define _MAP_MAX_Y               40
#define WORLD_SIZE               2400
#define WORLD_SIZE_DB            2400
#define WORLD_SIZE_DW            4800
#define WORLD_XSTART             0
#define WORLD_YSTART             0
#define WORLD_XMIN               0                                            // in Squares  AKA WX_FST
#define WORLD_XMAX               (WORLD_WIDTH - 1)                            // in Squares  AKA WX_LST
#define WORLD_YMIN               0
#define WORLD_YMAX               (WORLD_HEIGHT - 1)                           // in Squares  e.g., 40 - 1 = 39
#define WORLD_PMIN               0
#define WORLD_PMAX               (NUM_PLANES - 1)                             // e.g., 2 - 1 = 1
#define SZ_WORLD_BITFIELD        WORLD_WIDTH * WORLD_HEIGHT / SZ_PARAGRAPH_B  // e.g., 60 * 40 = 2400 / 16 = 150
#define WORLD_MAP_BITFIELD_SIZE  SZ_WORLD_BITFIELD * NUM_PLANES

// OGBUG: Generate_Terrain_Specials() writes past the map, this is the space for it
#define WORLD_OVERFLOW  (7 * WORLD_WIDTH)

// What is on the map
#define NUM_TERRAIN_TYPES   762
#define NUM_RESOURCE_TYPES  5
#define NUM_RIVERS          10
#define NUM_LANDMASSES      60
#define NUM_NODES           30
#define NUM_TOWERS          6
#define NUM_FORTRESSES      6
#define FORTRESS_COUNT_MAX  6
#define NUM_LAIRS           102
#define NUM_LAIRS_99        99
#define NUM_STRONG_LAIRS    25
#define NUM_WEAK_LAIRS      32

enum e_NODE_TYPE
{
    nt_Sorcery = 0,
    nt_Nature  = 1,
    nt_Chaos   = 2
};

enum e_NODE_FLAGS
{
    NF_NONE     = 0,
    NF_WARPED   = 1,
    NF_GUARDIAN = 2
};

enum e_LAIR_TYPE
{
    lt_NONE             = -1,   // N/A
    lt_Tower            =  0,   // N/A
    lt_Chaos_Node       =  1,   // Node, /* nt_Chaos   = 2 + 1 */
    lt_Nature_Node      =  2,   // Node, /* nt_Nature  = 1 + 1 */
    lt_Sorcery_Node     =  3,   // Node, /* nt_Sorcery = 0 + 1 */
    lt_Cave             =  4,   // ..., Random(5)
    lt_Dungeon          =  5,   // ..., sbr_Death
    lt_Ancient_Temple   =  6,   // Temple, Life
    lt_Keep             =  7,   // ..., sbr_Death
    lt_Monster_Lair     =  8,   // ..., Random(5)
    lt_Ruins            =  9,   // ..., sbr_Death
    lt_Fallen_Temple    = 10    // Temple, Life
};

#endif // DEFS_WORLD_DEFS_H
