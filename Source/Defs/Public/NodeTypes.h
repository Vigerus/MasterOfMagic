// Magic nodes. Same values as e_NODE_TYPE, they are saved.

#ifndef DEFS_NODE_TYPES_H
#define DEFS_NODE_TYPES_H

#include <cstdint>

enum class ENodeType : int8_t
{
    Sorcery = 0,
    Nature,
    Chaos,

    Count
};

constexpr int ToIndex(ENodeType Type)
{
    return static_cast<int>(Type);
}

#endif // DEFS_NODE_TYPES_H
