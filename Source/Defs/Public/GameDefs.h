// Game options, players and general limits

#ifndef DEFS_GAME_DEFS_H
#define DEFS_GAME_DEFS_H

#include <cstdint>

// Result of a function that did not fail. ST_FALSE is 0 too, so always compare with this name.
constexpr int16_t MOM_NO_ERROR = 0;

// New game options
enum e_Difficulty
{
    god_Intro,
    god_Easy,
    god_Normal,
    god_Hard,
    god_Impossible
};

enum e_Opponents
{
    goo_None,
    goo_One,
    goo_Two,
    goo_Three,
    goo_Four
};

enum e_LandSize
{
    gol_Small,
    gol_Medium,
    gol_Large
};

enum e_Magic
{
    gom_Weak,
    gom_Normal,
    gom_Powerful
};

#define NUM_DIFFICULTY_LEVEL  5  // Intro, Easy, Normal, Hard, Impossible

// Players
#define NUM_PLAYERS             6
#define PLAYER_COUNT_MAX        6
#define NUM_NONNPC_PLAYERS      5
// The people come first: players 0 to _person_count - 1. See Hotseat.h
inline int16_t _person_count = 1;
inline int16_t _person_at_screen = 0;
#define HUMAN_PLAYER_IDX        _person_at_screen
inline bool Is_Person(int player_idx) { return (player_idx >= 0) && (player_idx < _person_count); }
// The others in order: 0 is the first one
inline int16_t Get_Opponent(int index) { return static_cast<int16_t>((index < _person_at_screen) ? index : (index + 1)); }
// For loops over all others: starts with -1
inline int16_t Next_Opponent(int player_idx) { return static_cast<int16_t>((player_idx + 1 == _person_at_screen) ? (player_idx + 2) : (player_idx + 1)); }
#define NEUTRAL_PLAYER_IDX      5
#define MOO_MONSTER_PLAYER_IDX  6

enum enum_BANNER_COLOR_ID
{
    BNR_Blue  = 0,
    BNR_Green  = 1,
    BNR_Purple  = 2,
    BNR_Red  = 3,
    BNR_Yellow  = 4,
    BNR_Brown  = 5
};

// Banner colors
#define NUM_BANNER_SELECTIONS            5    // Newgame
#define NUM_BANNER_COLORS                6
#define NEUTRAL_PLAYER_BANNER_COLOR_IDX  5
#define NEUTRAL_PLAYER_BANNER_COLOR      50
#define BANNER_REMAP_COLOR_BASE          214  // first of the 5 palette indices a unit / city picture uses for its owner's banner shades (Replace_Color())
#define NUM_BANNER_REMAP_COLORS          5    // banner shades per banner: COL_Banners[] / COL_City_Banner[] hold 5 per banner
#define NEUTRAL_CITY_REMAP_COLOR_BASE    51   // first of the 5 palette indices a neutral city's banner shades are remapped to
#define REMAP_THRESHOLD                  21

// Limits
#define MAX_GOLD_RESERVE  30000
#define MAX_MANA_RESERVE  30000
#define MAX_SINT          30000
#define MAX_SINT2         32000
#define NUM_SCORES        10
#define NUM_EVENT_TYPES   19

#endif // DEFS_GAME_DEFS_H
