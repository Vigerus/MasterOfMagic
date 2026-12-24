#include <algorithm>
#include <optional>
#include <vector>

#include <gtest/gtest.h>

#include "OldGameBridge.h"
#include "OldGameLairs.h"

#include "MOM_DAT.h"
#include "MOX_DAT.h"

#include "Combat.h"
#include "NEXTTURN.h"

#include "Support/OldGame.h"

// _LAIRS is a window onto the module World.
class FOldLairWindow : public testing::Test
{
protected:
    static constexpr int16_t Computer = 1;

    static int16_t FindIntactLair()
    {
        const std::vector<FLair> Lairs = OldGameBridge::GetLairs().GetAll();
        // Behind the towers, which are cleared on both planes
        const auto Found = std::find_if(Lairs.begin() + (2 * NUM_TOWERS), Lairs.end(), [](const FLair & Lair) { return Lair.bIsIntact && (Lair.Guards[0].Count > 0); });
        return static_cast<int16_t>(Found - Lairs.begin());
    }
};


TEST_F(FOldLairWindow, ShowsALairThatWasCleared)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(777);
    ASSERT_TRUE(OldGameBridge::AreLairsInStep());

    const int16_t Slot = FindIntactLair();
    const s_LAIR Before = _LAIRS[Slot];
    EXPECT_EQ(OldGameBridge::FindLairSlot(Before.wx, Before.wy, Before.wp), Slot);
    for(int Count = 0; Count < 8; Count++)
    {
        Create_Unit(static_cast<int16_t>(ToIndex(EUnitType::GreatDrake)), Computer, Before.wx, Before.wy, Before.wp, 2000);
    }

    EXPECT_EQ(OldGameBridge::EnterLair(Slot, Computer), ELairResult::Won);
    EXPECT_EQ(_LAIRS[Slot].intact, ST_FALSE);
    EXPECT_FALSE(OldGameBridge::HasLair(Before.wx, Before.wy, Before.wp));
    EXPECT_EQ(OldGameBridge::FindLairSlot(Before.wx, Before.wy, Before.wp), ST_UNDEFINED);
    EXPECT_EQ(_combat_wx, Before.wx);
    EXPECT_EQ(_combat_wy, Before.wy);
    EXPECT_EQ(_combat_wp, Before.wp);
    EXPECT_TRUE(OldGameBridge::AreLairsInStep());
}


TEST_F(FOldLairWindow, ShowsRuins)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(777);

    constexpr int FirstFree = NUM_LAIRS - 3;
    const FMapPosition Position{{20, 10}, EPlane::Myrror};
    ASSERT_TRUE(OldGameBridge::GetLairs().HasRoomForRuins());
    OldGameBridge::AddRuins(Position, {{EUnitType::Hydra, 2, 2}, {EUnitType::HellHounds, 1, 1}}, 70);
    EXPECT_EQ(OldGameBridge::FindLairSlot(20, 10, MYRROR_PLANE), FirstFree);
    EXPECT_EQ(_LAIRS[FirstFree].type, lt_Ruins);
    EXPECT_EQ(_LAIRS[FirstFree].intact, ST_TRUE);
    EXPECT_EQ(_LAIRS[FirstFree].guard1_unit_type, ToIndex(EUnitType::Hydra));
    EXPECT_EQ(_LAIRS[FirstFree].guard1_count, 0x22);
    EXPECT_EQ(_LAIRS[FirstFree].guard2_count, 0x11);
    EXPECT_EQ(_LAIRS[FirstFree].Loot_Gold, 70);
    EXPECT_EQ(_LAIRS[FirstFree].Item_Count, 0);
    EXPECT_TRUE(OldGameBridge::AreLairsInStep());
}


// Without a window, as a computer player or the network will do it one day
TEST_F(FOldLairWindow, APrisonerJoinsInTheLair)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(777);

    const FWizardId Wizard = OldGameBridge::ToWizardId(Computer);
    const FMapPosition Position{{20, 10}, EPlane::Myrror};
    const int16_t UnitCount = _units;
    const std::unique_ptr<IUnits> Units = OldGameBridge::CreateUnits();
    const std::optional<EUnitType> Hero = Units->PickPrisoner(Wizard);
    ASSERT_TRUE(Hero.has_value());
    Units->AddPrisoner(Wizard, *Hero, Position);

    ASSERT_EQ(_units, UnitCount + 1);
    const s_UNIT & Unit = _UNITS[UnitCount];
    EXPECT_EQ(Unit.type, ToIndex(*Hero));
    EXPECT_EQ(Unit.owner_idx, Computer);
    EXPECT_EQ(OldGameBridge::ReadUnits().back().Position, Position);
    EXPECT_EQ(_players[Computer].Heroes[Unit.Hero_Slot].unit_idx, UnitCount);
}
