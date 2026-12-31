// What a player knows about the towns of others

#include <gtest/gtest.h>

#include "Archive.h"
#include "TownMemory.h"

namespace
{

FSeenTown MakeSeenTown(int X, int Population)
{
    FSeenTown Seen;
    Seen.Town.Id = FCityId(X + 1);
    Seen.Town.Name = "Linz";
    Seen.Town.Position = {{X, 10}, EPlane::Arcanus};
    Seen.Town.Population = Population;
    Seen.Garrison = {EUnitType{3}, EUnitType{5}};
    Seen.Turn = 12;
    return Seen;
}

} // namespace


TEST(UTownMemory, KeepsTheLastSight)
{
    UTownMemory Memory;
    Memory.Remember(MakeSeenTown(5, 3));
    Memory.Remember(MakeSeenTown(8, 1));
    Memory.Remember(MakeSeenTown(5, 4));

    ASSERT_EQ(Memory.GetTowns().size(), 2u);
    EXPECT_EQ(*Memory.FindAt({{5, 10}, EPlane::Arcanus}), MakeSeenTown(5, 4));
    EXPECT_EQ(Memory.FindAt({{5, 10}, EPlane::Myrror}), nullptr);

    Memory.Forget({{5, 10}, EPlane::Arcanus});
    EXPECT_EQ(Memory.FindAt({{5, 10}, EPlane::Arcanus}), nullptr);
    EXPECT_EQ(Memory.GetTowns().size(), 1u);
}


TEST(UTownMemory, SavesAndLoads)
{
    UTownMemory Memory;
    Memory.Remember(MakeSeenTown(5, 3));
    FSeenTown NeverInSight = MakeSeenTown(8, 1);
    NeverInSight.Garrison.reset();
    Memory.Remember(NeverInSight);
    FArchive Saved;
    Saved.Block("Memory", 1, [&] { Saved << Memory; });

    FArchive Loaded(Saved.GetData());
    UTownMemory Copy;
    Loaded.Block("Memory", 1, [&] { Loaded << Copy; });

    EXPECT_FALSE(Loaded.HasError());
    ASSERT_EQ(Copy.GetTowns().size(), 2u);
    EXPECT_EQ(*Copy.FindAt({{5, 10}, EPlane::Arcanus}), MakeSeenTown(5, 3));
    EXPECT_EQ(*Copy.FindAt({{8, 10}, EPlane::Arcanus}), NeverInSight);
}
