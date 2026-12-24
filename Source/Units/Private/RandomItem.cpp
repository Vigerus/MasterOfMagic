#include "RandomItem.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>

#include "ItemCalculation.h"
#include "RandomGenerator.h"

namespace
{

constexpr int PowerCostLimit = 200;     // of an item without special powers
constexpr int MaxAttempts = 50;

struct FIconRange
{
    int First;
    int Count;
};

// Index: it_
constexpr std::array IconRanges =
{
    FIconRange{0, 9},
    FIconRange{9, 11},
    FIconRange{20, 9},
    FIconRange{29, 9},
    FIconRange{38, 9},
    FIconRange{107, 9},
    FIconRange{72, 35},
    FIconRange{62, 10},
    FIconRange{47, 8},
    FIconRange{55, 7}
};


size_t GetMaxPowerCount(bool bIsPlain, int Type, std::optional<bool> bCanHaveFour)
{
    if(bIsPlain)
    {
        return 2;
    }
    // The original asks for the type before it is rolled, so the number depends on what was in memory. Here it is the type of the item.
    const bool bHasFour = (Type == it_Sword) || (Type == it_Mace) || (Type == it_Staff) || (Type == it_Wand);
    return bCanHaveFour.value_or(bHasFour) ? 4 : 3;
}


bool CanAdd(int NewPower, const FItemDesign & Design, bool bIsPlain, const FItemTables & Tables)
{
    const FItemPowerInfo & Info = Tables.Powers[static_cast<size_t>(NewPower)];
    const bool bFitsType = ((Info.ItemTypes >> Design.Type) & 1u) != 0;
    const bool bIsCheapEnough = !bIsPlain || (Info.Cost <= PowerCostLimit);
    const bool bHasKind = std::any_of(Design.Powers.begin(), Design.Powers.end(),
        [&Info, &Tables](int Power) { return Tables.Powers[static_cast<size_t>(Power)].Kind == Info.Kind; });
    return bFitsType && bIsCheapEnough && !bHasKind;
}

} // namespace


FItemDesign RollItemDesign(int Power, int CostLimit, const FItemTables & Tables, const FSpellTable & Spells, IRandom & Random,
    std::optional<bool> bCanHaveFour)
{
    assert(Tables.Powers.size() >= NUM_ITEM_POWER_BASIC);

    const bool bIsPlain = (Power == 1);
    const int UsedCostLimit = (CostLimit != 0) ? CostLimit : (700 + (Random.Roll(10) * 100));

    FItemDesign Design;
    Design.Type = Random.Roll(static_cast<int>(IconRanges.size())) - 1;
    const FIconRange & Icons = IconRanges[static_cast<size_t>(Design.Type)];
    Design.Icon = Icons.First + Random.Roll(Icons.Count) - 1;

    // The cost is only checked after a power is added, so an item can cost more than the limit.
    const size_t MaxPowerCount = GetMaxPowerCount(bIsPlain, Design.Type, bCanHaveFour);
    const auto IsDone = [&](int Attempts)
    {
        return !Design.Powers.empty()
            && ((Design.Powers.size() == MaxPowerCount) || (CalculateItem(Design, Tables, Spells).Cost > UsedCostLimit) || (Attempts > MaxAttempts));
    };
    for(int Attempts = 0; !IsDone(Attempts); Attempts++)
    {
        const int NewPower = Random.Roll(NUM_ITEM_POWER_BASIC) - 1;
        if(CanAdd(NewPower, Design, bIsPlain, Tables))
        {
            Design.Powers.push_back(NewPower);
        }
    }
    return Design;
}
