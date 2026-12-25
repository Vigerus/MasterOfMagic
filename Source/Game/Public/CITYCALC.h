/*
    City Calculations

    WIZARDS.EXE
        ovr120
        ovr142
*/

#ifndef CITYCALC_H
#define CITYCALC_H

#include "MOX_TYPE.h"



#ifdef __cplusplus
extern "C" {
#endif



/* the Resource Breakdown buffer: 15 2-byte lines (City_ovr55.c Resource_Breakdown() allocates and clears this many; MaximumTownDetails in the module) */
#define RESOURCE_BREAKDOWN_LINES  15



/*
    WIZARDS.EXE  ovr120
*/

// WZD o120p11
// drake178: WIZ_GlobalsUpkeep()
int16_t Player_Overland_Enchantments_Upkeep(int16_t player_idx);

// WZD o120p12
// drake178: UU_UNIT_OnSameTile()
// UU_UNIT_OnSameTile()

// WZD o120p14
// drake178: UU_BYTE_SortDescnd()
// UU_BYTE_SortDescnd()

// WZD o120p15
// drake178: TILE_GetUnits()
void Army_At_Square_1(int16_t wx, int16_t wy, int16_t wp, int16_t * troop_count, int16_t troops[]);

// WZD o120p16
// drake178: UU_WIZ_GetReligion()
// UU_WIZ_GetReligion()

// WZD o120p25
void Evict_Unit_With_Message(int16_t unit_idx);

// WZD o120p26
// drake178: Evict_Weakest_Unit()
void Evict_Weakest_Unit(int16_t unit_idx);



/*
    WIZARDS.EXE  ovr142
*/

// WZD o142p01
void Make_Road(int16_t wx, int16_t wy, int16_t wp);

// WZD o142p02
void Make_Road_Enchanted(int16_t wx, int16_t wy, int16_t wp);

// WZD o142p03
void o142p03_empty_function(int16_t wx, int16_t wy, int16_t wp);

// WZD o142p04
void NOOP_Current_Player_All_City_Areas(void);

// WZD o142p05
int16_t City_House_Count(int16_t city_idx);

// WZD o142p06
int16_t City_Food_Terrain(int16_t city_idx);

// WZD o142p08
int16_t Get_Useable_City_Area(int16_t city_wx, int16_t city_wy, int16_t city_wp, int16_t *wx_array, int16_t *wy_array);

/* 0 if the city is not growing */
int16_t City_N_Turns_To_Grow(int16_t city_idx);

// WZD o142p16
int16_t City_Current_Product_Cost(int16_t city_idx);

// WZD o142p17
// UU_AI_Fort_Defense()

// WZD o142p18

// WZD o142p19
void Record_Unknown_40H_Squares(void);

// WZD o142p21
void All_Outpost_Population_Growth(void);

// WZD o142p22
void Record_History(void);

// WZD o142p23
int16_t Astrologer_Power(int16_t player_idx);

// WZD o142p24
int16_t Astrologer_Strength(int16_t player_idx);

// WZD o142p25
int16_t Astrologer_Research(int16_t player_idx);

// WZD o142p26
int16_t Empire_Population_Points(int16_t player_idx);

// WZD o142p28
void Compute_Base_Values_For_Map_Square(int16_t wx, int16_t wy, int16_t wp, int16_t *MaxPop, int16_t *production_bonus, int16_t *gold_bonus, int16_t *unit_cost_reduction, int16_t *gold_units, int16_t *magic_units, int16_t *have_nightshade, int16_t *have_mithril, int16_t *have_adamantium, int16_t *have_shore, int16_t *is_unexplored);

// WZD o142p29
void Reset_City_Area_Bitfields(void);

// WZD o142p30
int16_t City_Area_Square_Is_Shared(int16_t city_area_square_wx, int16_t city_area_square_wy, int16_t city_wp);

// WZD o142p31
void City_Remove_Road(int16_t wx, int16_t wy, int16_t wp);



#ifdef __cplusplus
}
#endif

#endif  /* CITYCALC_H */
