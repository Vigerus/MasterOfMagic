// Races of units and towns. Fantastic units have the realm of their magic instead of a race.

#ifndef DEFS_RACES_H
#define DEFS_RACES_H

#include <cstdint>

// One byte, as s_CITY.race
enum class ERace : int8_t
{
    // Playable
    Barbarian = 0,
    Beastman,
    DarkElf,
    Draconian,
    Dwarf,
    Gnoll,
    Halfling,
    HighElf,
    HighMan,
    Klackon,
    Lizardman,
    Nomad,
    Orc,
    Troll,

    // Units any race can have
    Any = 14,

    // Fantastic units
    Arcane = 15,
    Nature,
    Sorcery,
    Chaos,
    Life,
    Death,

    Count
};

// For table lookups, and for code that still keeps the race in an integer
constexpr int ToIndex(ERace race)
{
    return static_cast<int>(race);
}

#endif // DEFS_RACES_H
