#include <string>

#include <gtest/gtest.h>

#include "MOM_DAT.h"
#include "MOX_SET.h"

#include "Explore.h"
#include "Fields.h"
#include "Hotseat.h"
#include "OldGameWizards.h"
#include "Input.h"
#include "LOADSAVE.h"
#include "LoadScr.h"
#include "Fonts.h"
#include "MOM_SCR.h"
#include "MOX_T4.h"
#include "MainScr.h"
#include "MainScr_Maps.h"
#include "VideoPages.h"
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


// As a person starts a game: two people, both with a wizard from the list
TEST(FHotseatWindows, NewGameForTwo)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(4711);
    constexpr FInput Human{0, 282, 100};
    constexpr FInput Ok{0, 283, 185};
    constexpr FInput FirstWizard{0, 205, 34};
    constexpr FInput SecondWizard{0, 205, 56};
    constexpr FInput Enter{12};
    constexpr FInput Done{0, 262, 181};
    constexpr FInput NextTurn{0, 280, 186};
    constexpr FInput FirstRace{0, 232, 52};
    constexpr FInput SecondRace{0, 232, 62};
    constexpr FInput FirstBanner{0, 240, 50};
    constexpr FInput SecondBanner{0, 240, 85};
    FOldGame::UseWindows([] { EXPECT_EQ(Newgame_Control(), ST_TRUE); },
        {Human, Ok, FirstWizard, Enter, FirstRace, FirstBanner, FirstWizard, SecondWizard, Enter, SecondRace, FirstBanner, SecondBanner});
    EXPECT_EQ(_person_count, 2);
    EXPECT_EQ(_person_at_screen, 0);
    for(int Player = 0; Player < _num_players; Player++)
    {
        for(int Other = 0; Other < Player; Other++)
        {
            EXPECT_NE(_players[Player].wizard_id, _players[Other].wizard_id) << Player << " " << Other;
            EXPECT_NE(_players[Player].banner_id, _players[Other].banner_id) << Player << " " << Other;
        }
    }
    // Merlin: 5 books of Life and 5 of Nature. Raven: 6 of Sorcery and 5 of Nature.
    EXPECT_EQ(_players[0].spellranks[sbr_Nature], 5);
    EXPECT_EQ(_players[0].spellranks[sbr_Chaos], 0);
    EXPECT_EQ(_players[1].spellranks[sbr_Sorcery], 6);
    EXPECT_EQ(_players[1].spellranks[sbr_Nature], 5);
    EXPECT_EQ(std::string(static_cast<const char *>(_players[0].name)), "Merlin");
    EXPECT_EQ(std::string(static_cast<const char *>(_players[1].name)), "Raven");
    EXPECT_GT(OldGameBridge::GetCastingSkill(1), 0);
    EXPECT_NE(_CITIES[0].race, _CITIES[1].race);
    EXPECT_EQ(_players[0].gold_reserve, _players[1].gold_reserve);
    FOldGame::UseWindows([]
    {
        Load_SAVE_GAM(8);
        Load_Hotseat(8);
        Loaded_Game_Update();
        const auto ShowMap = []
        {
            current_screen = scr_Main_Screen;
            Load_Palette(0, -1, 0);
            Apply_Palette();
            Main_Screen();
        };
        EXPECT_EQ(_person_count, 2);
        ShowMap();
        EXPECT_TRUE(Pass_Seat_To_Next_Person());
        const s_FORTRESS & Fortress = _FORTRESSES[1];
        EXPECT_EQ(_map_plane, Fortress.wp);
        EXPECT_EQ(Check_Square_Scouted(Fortress.wx, Fortress.wy, Fortress.wp), ST_TRUE);      // or its units are not drawn
        EXPECT_NE(_square_explored[(Fortress.wp * WORLD_SIZE) + (Fortress.wy * WORLD_WIDTH) + Fortress.wx], 0);
        ShowMap();
        EXPECT_FALSE(Pass_Seat_To_Next_Person());
    }, {Done, NextTurn, Enter, Done, NextTurn}, 40);
    Start_Hotseat(1);
}
