// Data that never changes during a game: loaded once, const for everyone, and passed to the constructor of whoever needs it.
// Only what the new code uses so far; fields are added when a module needs them.

#ifndef GAMEAPI_STATIC_DATA_H
#define GAMEAPI_STATIC_DATA_H

#include <vector>

#include "Races.h"

struct FUnitTypeInfo
{
    ERace Race = ERace::Barbarian;
    int Cost = 0;
    int TransportCapacity = 0;      // units it can carry, 0 for everything that is no ship
};

// Index: ToIndex(EUnitType)
using FUnitTypeTable = std::vector<FUnitTypeInfo>;

struct FSpellInfo
{
    int Realm = 0;                  // sbr_
    int Category = 0;               // scc_
};

// Index: ToIndex(ESpell)
using FSpellTable = std::vector<FSpellInfo>;

#endif // GAMEAPI_STATIC_DATA_H
