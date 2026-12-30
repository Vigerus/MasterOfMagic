#include <array>
#include <bitset>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "Archive.h"
#include "StrongId.h"

namespace
{

enum class EColor : int8_t
{
    None = -1,
    Red,
    Blue,
    Count
};

using FThingId = TStrongId<struct FThingIdTag>;

struct FThing
{
    FThingId Id;
    std::string Name;
    int16_t Gold = 0;
    EColor Color = EColor::None;
    bool bIsOpen = false;
    std::optional<int64_t> Price;

    void Serialize(FArchive & Archive)
    {
        Archive << Id << Name << Gold << Color << bIsOpen << Price;
    }

    bool operator==(const FThing &) const = default;
};

std::vector<FThing> MakeThings()
{
    return {
        FThing{FThingId(7), "Cave", -300, EColor::Blue, true, -5000000000},
        FThing{FThingId(8), "", 32000, EColor::None, false, std::nullopt}
    };
}

std::vector<uint8_t> Save(std::vector<FThing> Things, uint32_t Version = 1)
{
    FArchive Archive;
    uint32_t Number = 0xDEADBEEF;
    Archive.Block("Number", 1, [&] { Archive << Number; });
    Archive.Block("Things", Version, [&] { Archive << Things; });
    EXPECT_FALSE(Archive.HasError());
    return Archive.GetData();
}

// Loads as the game does, and returns false for damaged data.
bool Load(const std::vector<uint8_t> & Data, std::vector<FThing> & Things, uint32_t Version = 1)
{
    FArchive Archive(Data);
    uint32_t Number = 0;
    Archive.Block("Things", Version, [&] { Archive << Things; });
    Archive.Block("Number", 1, [&] { Archive << Number; });
    return !Archive.HasError();
}

} // namespace


TEST(FArchive, LoadsWhatWasSaved)
{
    std::vector<FThing> Things;
    EXPECT_TRUE(Load(Save(MakeThings()), Things));
    EXPECT_EQ(Things, MakeThings());
}


TEST(FArchive, LoadsABitsetFromAnArrayOfBool)
{
    FArchive Old;
    std::array<bool, 10> Flags = {true, false, false, true, false, false, false, false, false, true};
    Old.Block("Flags", 1, [&] { Old << Flags; });

    FArchive New(Old.GetData());
    std::bitset<10> Bits;
    New.Block("Flags", 1, [&] { New << Bits; });
    EXPECT_FALSE(New.HasError());
    EXPECT_EQ(Bits, std::bitset<10>("1000001001"));

    FArchive Again;
    Again.Block("Flags", 1, [&] { Again << Bits; });
    EXPECT_EQ(Again.GetData(), Old.GetData());
}


TEST(FArchive, HasTheSameBytesOnEveryComputer)
{
    FArchive Archive;
    int16_t Number = -2;
    Archive.Block("A", 3, [&] { Archive << Number; });
    const std::vector<uint8_t> & Data = Archive.GetData();
    ASSERT_EQ(Data.size(), 12u + 5u + 4u + 4u + 8u + 2u);
    EXPECT_EQ(Data[12], 1);
    EXPECT_EQ(Data[16], 'A');
    EXPECT_EQ(Data[17], 3);
    EXPECT_EQ(Data[33], 0xFE);
    EXPECT_EQ(Data[34], 0xFF);
}


TEST(FArchive, ReadsOlderVersions)
{
    FArchive Old;
    int32_t Gold = 5;
    Old.Block("Wizard", 1, [&] { Old << Gold; });

    FArchive New(Old.GetData());
    int32_t LoadedGold = 0;
    int32_t Mana = 77;
    New.Block("Wizard", 2, [&]
    {
        New << LoadedGold;
        if(New.Version() >= 2)
        {
            New << Mana;
        }
    });
    EXPECT_FALSE(New.HasError());
    EXPECT_EQ(LoadedGold, 5);
    EXPECT_EQ(Mana, 77);
}


TEST(FArchive, RefusesNewerVersionsAndMissingBlocks)
{
    std::vector<FThing> Things;
    EXPECT_FALSE(Load(Save(MakeThings(), 2), Things, 1));

    FArchive Archive(Save(MakeThings()));
    EXPECT_TRUE(Archive.HasBlock("Things"));
    EXPECT_FALSE(Archive.HasBlock("Lairs"));
    Archive.Block("Lairs", 1, [] {});
    EXPECT_TRUE(Archive.HasError());
}


TEST(FArchive, RefusesABlockThatIsNotReadCompletely)
{
    FArchive Archive(Save(MakeThings()));
    uint16_t Half = 0;
    Archive.Block("Number", 1, [&] { Archive << Half; });
    EXPECT_TRUE(Archive.HasError());
}


TEST(FArchive, RefusesValuesOutsideOfAnEnum)
{
    FArchive Saved;
    int32_t Number = 2;
    Saved.Block("Color", 1, [&] { Saved << Number; });

    FArchive Loaded(Saved.GetData());
    EColor Color = EColor::Red;
    Loaded.Block("Color", 1, [&] { Loaded << Color; });
    EXPECT_TRUE(Loaded.HasError());
}


TEST(FArchive, SurvivesDamagedData)
{
    const std::vector<uint8_t> Good = Save(MakeThings());
    std::vector<FThing> Things;

    for(size_t Size = 0; Size < Good.size(); Size++)
    {
        EXPECT_FALSE(Load(std::vector<uint8_t>(Good.begin(), Good.begin() + static_cast<std::ptrdiff_t>(Size)), Things)) << Size;
    }
    for(size_t Position = 0; Position < Good.size(); Position++)
    {
        for(const int Change : {0x01, 0x80, 0xFF})
        {
            std::vector<uint8_t> Damaged = Good;
            Damaged[Position] = static_cast<uint8_t>(Damaged[Position] ^ Change);
            // Only the version number has no checksum: a lower one looks like an older save.
            if(Load(Damaged, Things))
            {
                EXPECT_EQ(Things, MakeThings()) << Position;
            }
        }
    }
}


TEST(FIdGenerator, NeverGivesAnIdTwice)
{
    FIdGenerator Ids;
    const FThingId First = Ids.Create<FThingId>();
    EXPECT_TRUE(First.IsValid());
    EXPECT_FALSE(FThingId().IsValid());

    FArchive Saved;
    Saved.Block("Ids", 1, [&] { Saved << Ids; });
    const FThingId Second = Ids.Create<FThingId>();
    EXPECT_NE(First, Second);

    FIdGenerator LoadedIds;
    FArchive Loaded(Saved.GetData());
    Loaded.Block("Ids", 1, [&] { Loaded << LoadedIds; });
    EXPECT_EQ(LoadedIds.Create<FThingId>(), Second);
}
