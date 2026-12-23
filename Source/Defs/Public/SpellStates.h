// How far a wizard is with a spell. Same values as e_SPELL_LIBRARY_STATUS, they are saved.

#ifndef DEFS_SPELL_STATES_H
#define DEFS_SPELL_STATES_H

#include <cstdint>

enum class ESpellState : uint8_t
{
    Unknown = 0,
    Knowable,           // in the wizard's books, can come up for research later
    Known,
    Researchable,       // can be chosen for research now

    Count
};

constexpr int ToIndex(ESpellState State)
{
    return static_cast<int>(State);
}

#endif // DEFS_SPELL_STATES_H
