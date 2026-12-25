#include <string>

#include <gtest/gtest.h>

#include "MOM_DAT.h"
#include "MOX_SET.h"

#include "Hotseat.h"
#include "NEXTTURN.h"
#include "NewGame.h"
#include "MOX_DAT.h"
#include "OldGameBridge.h"
#include "OldGameUnits.h"
#include "OldGameTowns.h"

#include "Support/OldGame.h"


TEST(FHotseatWindows, Options)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(4711);
    const std::string Pictures = FOldGame::UseWindows([] { Newgame_Screen_0(); }, {});
    EXPECT_FALSE(Pictures.empty());
}


TEST(FHotseatWindows, HandOver)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(4711);
    Start_Hotseat(2);
    FOldGame::UseWindows([] { Hand_Over_Popup(1); }, {{13}});
    Start_Hotseat(1);
}


TEST(FHotseatWindows, TwoPeopleTakeTurns)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(4711);
    Start_Hotseat(2);
    const int FirstTurn = _turn;
    for(int Turn = 0; Turn < 30; Turn++)
    {
        for(int Player = 0; Player < 2; Player++)       // so that nobody has to choose a spell
        {
            _players[Player].researching_spell_idx = ToIndex(ESpell::GiantStrength);
            _players[Player].research_cost_remaining = 20000;
        }
        FOldGame::UseWindows([]
        {
            EXPECT_EQ(_person_at_screen, 0);
            ASSERT_TRUE(Pass_Seat_To_Next_Person());
            EXPECT_EQ(_person_at_screen, 1);
            EXPECT_EQ(_current_player_idx, 1);
            ASSERT_FALSE(Pass_Seat_To_Next_Person());
            Next_Turn_Proc();
            Start_Turn_Of_First_Person();
        }, {});
        ASSERT_TRUE(OldGameBridge::AreUnitsInStep()) << _turn;
        ASSERT_EQ(_person_at_screen, 0);
    }
    EXPECT_EQ(_turn, FirstTurn + 30);
    Start_Hotseat(1);
}
