#include "RandomGenerator.h"

#include <cassert>
#include <numeric>
#include <vector>

int FRandom::Roll(int Sides)
{
    assert(Sides > 0);
    if(Sides <= 0)
    {
        return 1;
    }

    // Nine steps of a shift register, each gives one bit
    uint32_t Result = 0;
    for(int Step = 0; Step < 9; Step++)
    {
        const uint32_t Bit = (State ^ (State >> 1) ^ (State >> 2) ^ (State >> 4) ^ (State >> 6) ^ (State >> 31)) & 1;
        Result = (Result << 1) | Bit;
        State = (State >> 1) | (Bit << 31);
    }
    if(State == 0)
    {
        State = 12478;
    }
    return static_cast<int>(Result % static_cast<uint32_t>(Sides)) + 1;
}


int RollWeighted(IRandom & Random, std::span<const int> Weights)
{
    std::vector<int> Halved(Weights.begin(), Weights.end());

    int Total = std::accumulate(Halved.begin(), Halved.end(), 0);
    while(Total >= 512)
    {
        for(int & Weight : Halved)
        {
            Weight /= 2;
        }
        Total = std::accumulate(Halved.begin(), Halved.end(), 0);
    }
    if(Total == 0)
    {
        return 0;
    }

    int Remainder = Random.Roll(Total);
    size_t Choice = 0;
    while(((Remainder -= Halved[Choice]) > 0) && ((Choice + 1) < Halved.size()))
    {
        Choice++;
    }
    return static_cast<int>(Choice);
}
