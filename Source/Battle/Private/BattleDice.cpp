#include "BattleDice.h"

#include <algorithm>

#include "RandomGenerator.h"

namespace
{

constexpr int Sides = 10;
constexpr int LowestSuccess = 8;


int CountSuccesses(IRandom & Random, int DiceCount, int Needed)
{
    int Successes = 0;
    for(int Die = 0; Die < DiceCount; Die++)
    {
        Successes += (Random.Roll(Sides) >= Needed) ? 1 : 0;
    }
    return Successes;
}

} // namespace


int RollHits(IRandom & Random, int Strength, int ToHit)
{
    return CountSuccesses(Random, Strength, std::min(LowestSuccess - ToHit, Sides));
}


int RollBlocks(IRandom & Random, int Defense, int ToBlock)
{
    return CountSuccesses(Random, Defense, LowestSuccess - ToBlock);
}
