#ifndef UNITS_STACK_MOVES_H
#define UNITS_STACK_MOVES_H

#include <cstdint>
#include <vector>

#include "IMapPathfinder.h"

struct FUnit;
struct FUnitTypeInfo;

// How one unit of a stack moves
struct FTraveller
{
    FTraveller(const FUnit & Unit, const FUnitTypeInfo & Info, uint32_t ItemPowers);

    bool HasMoveFlag(uint32_t Flag) const { return (MoveFlags & Flag) != 0; }
    bool IsGhost() const { return bIsNonCorporeal || bHasWraithForm; }
    bool NeedsShip() const;

    uint32_t MoveFlags = 0;             // MV_, of the type
    bool bIsShip = false;               // carries others, some of them fly
    bool bIsNonCorporeal = false;       // the type
    bool bHasWraithForm = false;        // from a spell or an item, as all that follows
    bool bHasWraithFormSpell = false;
    bool bHasWaterWalking = false;
    bool bHasPathfinding = false;
    bool bHasFlightSpell = false;       // Flight or Wind Walking
    bool bHasMagicFlight = false;       // these, wings of Chaos Channels, or an item
    bool bIsWindWalker = false;         // spell or type. Carries the whole stack.
};

FMoveAbilities CombineMoveAbilities(const std::vector<FTraveller> & Stack);

#endif // UNITS_STACK_MOVES_H
