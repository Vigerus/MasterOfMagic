#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include "RandomGenerator.h"

#include "random.h"

// The new generator must give what the old one gives.
TEST(FRandom, IsTheGeneratorOfTheOldGame)
{
    for(const uint32_t Seed : {1u, 12345u, 0x35683568u, 0xFFFFFFFFu, 0x80000000u, 0u})
    {
        FRandom New(Seed);
        Set_Random_Seed(Seed);
        for(int Index = 0; Index < 20000; Index++)
        {
            const int Sides = 1 + (Index % 1000);
            ASSERT_EQ(New.Roll(Sides), Random(static_cast<int16_t>(Sides))) << "seed " << Seed << " roll " << Index;
            ASSERT_EQ(New.GetState(), Get_Random_Seed());
        }
    }
}


TEST(FRandom, WeightedChoiceIsTheOneOfTheOldGame)
{
    FRandom Weights(99);
    for(int Index = 0; Index < 5000; Index++)
    {
        std::vector<int> NewWeights;
        std::vector<int16_t> OldWeights;
        const int Count = Weights.Roll(12);
        for(int Item = 0; Item < Count; Item++)
        {
            NewWeights.push_back((Index % 7 == 0) ? 0 : (Weights.Roll(300) - 1));
            OldWeights.push_back(static_cast<int16_t>(NewWeights.back()));
        }

        const uint32_t Seed = static_cast<uint32_t>(Index) * 7919u + 1u;
        FRandom New(Seed);
        Set_Random_Seed(Seed);
        ASSERT_EQ(RollWeighted(New, NewWeights), Get_Weighted_Choice(OldWeights.data(), static_cast<int16_t>(Count)));
        ASSERT_EQ(New.GetState(), Get_Random_Seed());
    }
}
