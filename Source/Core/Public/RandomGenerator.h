#ifndef CORE_RANDOM_GENERATOR_H
#define CORE_RANDOM_GENERATOR_H

#include <cstdint>
#include <span>

#include "Archive.h"

class IRandom
{
public:
    virtual ~IRandom() = default;

    // 1 to Sides. The generator of the original gives 9 bits per roll, so more than 512 never comes up,
    // and small numbers are a little more likely.
    virtual int Roll(int Sides) = 0;
};

// The generator of the original game, see Random() in Engine/Private/random.cpp: the same seed gives the same rolls.
class FRandom final : public IRandom
{
public:
    explicit FRandom(uint32_t Seed = 1) : State(Seed) {}

    int Roll(int Sides) override;

    uint32_t GetState() const { return State; }
    void SetState(uint32_t NewState) { State = NewState; }

    void Serialize(FArchive & Archive) { Archive << State; }

private:
    uint32_t State = 1;
};

// Picks an index, each with a chance according to its weight. Returns 0 when all weights are 0. The weights must not be negative.
// As Get_Weighted_Choice() of the original, which also halves the weights until their sum is below 512.
int RollWeighted(IRandom & Random, std::span<const int> Weights);

#endif // CORE_RANDOM_GENERATOR_H
