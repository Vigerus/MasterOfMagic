// What guards a treasure on the map. Same values as e_LAIR_TYPE, they are saved.

#ifndef DEFS_LAIR_TYPES_H
#define DEFS_LAIR_TYPES_H

#include <cstdint>

enum class ELairType : int8_t
{
    None = -1,

    Tower = 0,
    ChaosNode,
    NatureNode,
    SorceryNode,
    Cave,
    Dungeon,
    AncientTemple,
    Keep,
    MonsterLair,
    Ruins,
    FallenTemple,

    Count
};

constexpr int ToIndex(ELairType Type)
{
    return static_cast<int>(Type);
}

#endif // DEFS_LAIR_TYPES_H
