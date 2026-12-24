#include <cstdint>
#include <string>

#include <gtest/gtest.h>

#include "OldGameBridge.h"
#include "OldGameHeroes.h"

#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "MOX_DEF.h"

#include "CITYCALC.h"
#include "Spells132.h"

#include "Support/OldGame.h"

namespace
{

constexpr int16_t Person = 0;
constexpr int16_t Computer = 1;
constexpr int16_t Type = 7;

} // namespace


// Hired, killed and hired again: _HEROES2 and the module stay the same, with what the old code left in the window.
TEST(FOldGameHeroes, FollowTheOldCode)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(4711);
    ASSERT_TRUE(OldGameBridge::AreHeroesInStep());

    for(const int16_t Player : {Person, Computer})
    {
        const s_HERO & Hero = _HEROES2[Player]->heroes[Type];
        Hire_Hero(Player, Type, Hero_Slot_Open(Player), ST_FALSE);
        OldGameBridge::SetHeroGone(Player, Type);
        EXPECT_EQ(Hero.Level, -20);
        EXPECT_TRUE(OldGameBridge::AreHeroesInStep());

        const int16_t Unit = static_cast<int16_t>(_units - 1);
        const std::string Name = _players[Player].Heroes[_UNITS[Unit].Hero_Slot].name;
        _UNITS[Unit].XP = 1000;
        Kill_Unit(Unit, kt_Normal);
        EXPECT_EQ(Hero.Level, 8);           // positive: he offers himself again
        EXPECT_EQ(OldGameBridge::CountDeadHeroes(Player), 0);
        EXPECT_TRUE(OldGameBridge::AreHeroesInStep());
        if(Player == Person)
        {
            EXPECT_EQ(hero_names_table[Type].name, Name);
            EXPECT_EQ(hero_names_table[Type].experience_points, 1000);
        }

        Hire_Hero(Player, Type, Hero_Slot_Open(Player), ST_FALSE);
        EXPECT_EQ(Hero.Level, HL_GRANDLORD);
        EXPECT_EQ(_UNITS[_units - 1].Level, HL_GRANDLORD);
        Kill_Unit(static_cast<int16_t>(_units - 1), kt_Disappeared);
        EXPECT_EQ(Hero.Level, -20);
        EXPECT_TRUE(OldGameBridge::AreHeroesInStep());
    }
}


TEST(FOldGameHeroes, AreNoticedWhenTheyDiffer)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(4711);
    _HEROES2_writable[Computer]->heroes[Type].Level = 3;
    EXPECT_FALSE(OldGameBridge::AreHeroesInStep());
    OldGameBridge::TakeOverGame();
    EXPECT_TRUE(OldGameBridge::AreHeroesInStep());
}
