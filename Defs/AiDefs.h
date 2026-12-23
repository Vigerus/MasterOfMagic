// Computer players

#ifndef DEFS_AI_DEFS_H
#define DEFS_AI_DEFS_H

// Also compared as a scale, for example > PRS_Ruthless
enum e_AI_PERSONALITY
{
    PRS_Maniacal    = 0,
    PRS_Ruthless    = 1,
    PRS_Aggressive  = 2,
    PRS_Chaotic     = 3,
    PRS_Lawful      = 4,
    PRS_Peaceful    = 5
};

enum e_AI_OBJECTIVE
{
    OBJ_Pragmatist     = 0,
    OBJ_Militarist     = 1,
    OBJ_Theurgist      = 2,
    OBJ_Perfectionist  = 3,
    OBJ_Expansionist   = 4
};

// The same values as e_AI_OBJECTIVE
#define AI_OBJ_PRAGMATIST     0
#define AI_OBJ_MILITARIST     1
#define AI_OBJ_THEURGIST      2
#define AI_OBJ_PERFECTIONIST  3
#define AI_OBJ_EXPANSIONIST   4

// Limits
#define MAX_AI_STACKS   80
#define MAX_AI_TARGETS  25
#define MAX_AI_FERRIES  15

// Stack abilities
#define AICAP_None       0x00
#define AICAP_Transport  0x01
#define AICAP_RoadBuild  0x02
#define AICAP_Purify     0x04
#define AICAP_LandOnly   0x08
#define AICAP_WindWalk   0x10
#define AICAP_Hero       0x20
#define AICAP_Melding    0x40
#define AICAP_Settler    0x80

// g_ai_evaluation_map: strength / 10 and two flags
#define AI_TARGET_STRENGTH_MASK  0x3FFF
#define AI_TARGET_NONHOSTILE     0x4000
#define AI_TARGET_SITE           0x8000

enum e_AI_OWN_STACK_TYPE
{
    AISTK_Unknown = 0,
    AISTK_Roamer = 1,           /* Free/Roaming  (not sitting on a Site) */
    AISTK_DNE = 2,              /* DNE */
    AISTK_Garrison = 3,         /* Garrison - City, Node, Tower (sitting on a Site, assumed to be garrisoned in a City or protecting a Node or Tower) */
    AISTK_FortressGarrison = 4, /* Garrison - Fortress City     (sitting on a Site, which is the player's Fortress City) */
    AISTK_OVERRUN = 5
};

enum e_LANDMASS_TYPE
{
    lmt_Unevaluated             = 0,
    lmt_Own                     = 1,  /* Own vs. Contested;  Decisively held — own unit-cost > 10 × enemy unit-cost. Not "I'm the only one here," just "I'm overwhelmingly stronger." */
    lmt_Contested               = 2,  /* Own vs. Contested;  Own city + non-trivial enemy unit-cost. Name matches. */
    lmt_NoOwnCity               = 3,  /* 'Nay Own City';  Units may be roaming freely on the landmass — that doesn't count as "presence" here. */
    lmt_NoOwnCityAndAllyHasCity = 4,  /* Purpose: flag landmasses that should be ignore/excluded; ally-only landmass OR no occupieable square; not just 'Nay Own City, Yay Ally City'; */
    lmt_Leaveable               = 5,  /* Embarkation square was found — set when a dock square is reachable. Logically "we can depart from here," not "we have decided to abandon." */
    lmt_NoTargets               = 6   /* No attackable enemies, lairs, or nodes worth targeting. */
};

#endif // DEFS_AI_DEFS_H
