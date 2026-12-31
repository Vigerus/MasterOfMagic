// Where a player saw the units of others last

#include <gtest/gtest.h>

#include "Archive.h"
#include "UnitMemory.h"

namespace
{

FSeenUnit MakeSeenUnit(int Id, int X)
{
    return FSeenUnit{FUnitId(Id), EUnitType::HeroSage, FWizardId(2), {{X, 10}, EPlane::Myrror}, 12};
}

} // namespace


TEST(UUnitMemory, KeepsAUnitWhereItWasSeenLast)
{
    UUnitMemory Memory;
    Memory.Remember(MakeSeenUnit(1, 5));
    Memory.Remember(MakeSeenUnit(2, 5));
    Memory.Remember(MakeSeenUnit(1, 7));
    ASSERT_EQ(Memory.GetUnits().size(), 2u);
    EXPECT_EQ(Memory.GetUnits()[0], MakeSeenUnit(2, 5));
    EXPECT_EQ(Memory.GetUnits()[1], MakeSeenUnit(1, 7));

    Memory.ForgetAt({{5, 10}, EPlane::Arcanus});
    EXPECT_EQ(Memory.GetUnits().size(), 2u);
    Memory.ForgetAt({{5, 10}, EPlane::Myrror});
    ASSERT_EQ(Memory.GetUnits().size(), 1u);
    EXPECT_EQ(Memory.GetUnits()[0], MakeSeenUnit(1, 7));
}


TEST(UUnitMemory, Fades)
{
    UUnitMemory Memory;
    Memory.Remember(MakeSeenUnit(1, 5));        // in turn 12
    Memory.ForgetBefore(12);
    EXPECT_EQ(Memory.GetUnits().size(), 1u);
    Memory.ForgetBefore(13);
    EXPECT_TRUE(Memory.GetUnits().empty());
}


TEST(UUnitMemory, SavesAndLoads)
{
    UUnitMemory Memory;
    Memory.Remember(MakeSeenUnit(1, 5));
    Memory.Remember(MakeSeenUnit(2, 6));
    Memory.ChangeIds([](FUnitId Unit) { return (Unit == FUnitId(1)) ? FUnitId(9) : FUnitId(); });      // the second one is dead
    FArchive Saved;
    Saved.Block("Memory", 1, [&] { Saved << Memory; });

    FArchive Loaded(Saved.GetData());
    UUnitMemory Copy;
    Loaded.Block("Memory", 1, [&] { Loaded << Copy; });

    EXPECT_FALSE(Loaded.HasError());
    ASSERT_EQ(Copy.GetUnits().size(), 2u);
    EXPECT_EQ(Copy.GetUnits()[0], MakeSeenUnit(9, 5));
    EXPECT_FALSE(Copy.GetUnits()[1].Id.IsValid());
}
