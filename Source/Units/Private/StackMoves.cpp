#include "StackMoves.h"

#include <algorithm>
#include <bit>

#include "HeroDefs.h"
#include "IUnits.h"

namespace
{

// These powers of items have the same bits as the spells.
static_assert(IP_WRAITH_FORM == UE_WRAITH_FORM);
static_assert(IP_WATER_WALKING == UE_WATER_WALKING);
static_assert(IP_PATHFINDING == UE_PATH_FINDING);
static_assert(IP_FLIGHT == UE_FLIGHT);

constexpr uint32_t KnownMoveFlags = MV_CAVALRY | MV_FORESTER | MV_MOUNTAINEER | MV_SWIMMING | MV_SAILING | MV_FLYING;


template<typename TCondition>
bool AnyOf(const std::vector<FTraveller> & Stack, TCondition Condition)
{
    return std::any_of(Stack.begin(), Stack.end(), Condition);
}


template<typename TNumber>
int Sum(const std::vector<FTraveller> & Stack, TNumber GetNumber)
{
    int Result = 0;
    for(const FTraveller & Unit : Stack)
    {
        Result += GetNumber(Unit);
    }
    return Result;
}


// The original counts the ways over water, not the units: one with two ways also makes up for one without any.
int CountWaysToSwim(const FTraveller & Unit)
{
    return (Unit.bHasWaterWalking ? 1 : 0) + ((Unit.IsGhost() || Unit.HasMoveFlag(MV_SWIMMING)) ? 1 : 0);
}


int CountWaysToFly(const FTraveller & Unit)
{
    return (Unit.HasMoveFlag(MV_FLYING) ? 1 : 0) + (Unit.bHasMagicFlight ? 1 : 0);
}


// A ghost that flies by nature does not count when it is asked whether all can fly.
int CountWaysToFlyTogether(const FTraveller & Unit)
{
    return ((Unit.HasMoveFlag(MV_FLYING) && !Unit.IsGhost()) ? 1 : 0) + (Unit.bHasMagicFlight ? 1 : 0);
}


// For a stack where some swim and others fly. Those who can do both should count only once as swimmers or flyers,
// but the original also takes off one for each way of moving of a unit in Wraith Form. So the result can be negative.
int CountSwimmersAmongFlyers(const FTraveller & Unit)
{
    int Count = (Unit.HasMoveFlag(MV_SWIMMING) ? 1 : 0) + (Unit.bHasWaterWalking ? 1 : 0) + (Unit.IsGhost() ? 1 : 0);
    if(Unit.bHasWraithForm)
    {
        Count -= std::popcount(Unit.MoveFlags & KnownMoveFlags);
    }
    else if(Unit.bIsNonCorporeal && Unit.HasMoveFlag(MV_FLYING))
    {
        Count--;
    }
    if(Unit.bHasMagicFlight && (Unit.bHasWaterWalking || Unit.IsGhost()))
    {
        Count--;
    }
    return Count;
}

} // namespace


FTraveller::FTraveller(const FUnit & Unit, const FUnitTypeInfo & Info, uint32_t ItemPowers)
    : MoveFlags(Info.MoveFlags)
    , bIsShip(Info.TransportCapacity > 0)
    , bIsNonCorporeal((Info.Abilities & UA_NONCORPOREAL) != 0)
{
    const uint32_t SpellsAndItems = Unit.Enchantments | ItemPowers;
    bHasWraithForm = (SpellsAndItems & UE_WRAITH_FORM) != 0;
    bHasWraithFormSpell = (Unit.Enchantments & UE_WRAITH_FORM) != 0;
    bHasWaterWalking = (SpellsAndItems & UE_WATER_WALKING) != 0;
    bHasPathfinding = (SpellsAndItems & UE_PATH_FINDING) != 0;
    bHasFlightSpell = (Unit.Enchantments & (UE_FLIGHT | UE_WIND_WALKING)) != 0;
    bHasMagicFlight = bHasFlightSpell || ((ItemPowers & IP_FLIGHT) != 0) || ((Unit.Mutations & CC_FLIGHT) != 0);
    bIsWindWalker = ((Unit.Enchantments & UE_WIND_WALKING) != 0) || ((Info.Abilities & UA_WINDWALKING) != 0);
}


// Original bug: ghosts need a ship, too.
bool FTraveller::NeedsShip() const
{
    return !HasMoveFlag(MV_FLYING | MV_SAILING | MV_SWIMMING) && !bHasMagicFlight && !bHasWaterWalking;
}


FMoveAbilities CombineMoveAbilities(const std::vector<FTraveller> & Stack)
{
    FMoveAbilities Result;
    if(Stack.empty())
    {
        return Result;
    }
    const int UnitCount = static_cast<int>(Stack.size());

    // Original bug: Wraith Form from an item does not count here.
    const bool bAllGhosts = !AnyOf(Stack, [](const FTraveller & Unit) { return !Unit.bIsNonCorporeal && !Unit.bHasWraithFormSpell; });
    const bool bPathfinding = AnyOf(Stack, [](const FTraveller & Unit) { return Unit.bHasPathfinding; });
    Result.bForester = bAllGhosts || bPathfinding || AnyOf(Stack, [](const FTraveller & Unit) { return Unit.HasMoveFlag(MV_FORESTER); });
    Result.bMountaineer = bAllGhosts || bPathfinding || AnyOf(Stack, [](const FTraveller & Unit) { return Unit.HasMoveFlag(MV_MOUNTAINEER); });
    Result.bSailing = AnyOf(Stack, [](const FTraveller & Unit) { return Unit.HasMoveFlag(MV_SAILING); });

    const bool bCarriedThroughTheAir = AnyOf(Stack, [](const FTraveller & Unit)
    {
        return Unit.bIsWindWalker || (Unit.bIsShip && (Unit.bHasFlightSpell || Unit.HasMoveFlag(MV_FLYING)));
    });
    Result.bSwimming = Sum(Stack, CountWaysToSwim) >= UnitCount;
    Result.bFlying = bCarriedThroughTheAir || (Sum(Stack, CountWaysToFlyTogether) >= UnitCount);

    // Some fly and the others swim: together they only swim.
    const int Flyers = Sum(Stack, CountWaysToFly);
    const int Swimmers = Sum(Stack, CountSwimmersAmongFlyers);
    if((Flyers + Swimmers) >= UnitCount)
    {
        Result.bSwimming = (Swimmers != 0);
        if((Flyers == 0) || (Swimmers <= 0))
        {
            Result.bFlying = (Flyers != 0);
        }
    }
    return Result;
}
