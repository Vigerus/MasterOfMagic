#ifndef RACETYPE_H
#define RACETYPE_H

#include "MOX_TYPE.h"
#include "Races.h"



/*
21 race type  {0,...,20}

at some point, 46 + rt is used to index SPELLSCR
but, the names and descriptions are incongruent/misaligned

*/
enum e_RACE_HOUSE_TYPE
{
    rht_Standard  = 0,
    rht_Tree      = 1,
    rht_Mound     = 2
};

// sizeof=0x18  24
struct s_RACE_TYPE
{
    /* 00 */ char ** name;  // pass to Print(), etc. like `*_race_type_table[Arcanus_Races[itr2]].name` (deref ** to *), not `&_race_type_table[Arcanus_Races[itr2]].name[0]`, which is a char**
    /* 02 */ int16_t cant_build_count;
    /* 04 */ int16_t cant_build[7];  // enum BLD_TYPE
    /* 12 */ int16_t outpost_growth_rate;  // base 10
    /* 14 */ int16_t Growth_Mod;
    /* 16 */ int16_t house_type;  /* enum e_RACE_OUSE_TYPE */
    /* 18 */
};

// HOUSES   tree
// HOUSES   rocks
// HOUSES   house
// HOUSES   tree house
// HOUSES   mound


#ifdef __cplusplus
extern "C" {
#endif

extern char * _race_type_names[21];

extern struct s_RACE_TYPE _race_type_table[14];



#ifdef __cplusplus
}
#endif

#endif  /* RACETYPE_H */