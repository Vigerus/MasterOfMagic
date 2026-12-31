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
#include "OldGameStart.h"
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
        for(int Player = 0; Player < 2; Player++)       // so that nobody has to choose anything
        {
            _players[Player].researching_spell_idx = ToIndex(ESpell::GiantStrength);
            _players[Player].research_cost_remaining = 20000;
            _players[Player].gold_reserve = 0;              // no offers, their windows need a click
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
    constexpr FInput FirstSpell{0, 60, 35};
    constexpr FInput Done{0, 262, 181};
    constexpr FInput NextTurn{0, 280, 186};
    constexpr FInput FirstRace{0, 232, 52};
    constexpr FInput SecondRace{0, 232, 62};
    constexpr FInput FirstBanner{0, 240, 50};
    constexpr FInput SecondBanner{0, 240, 85};
    FOldGame::UseWindows([]
        {
            const std::optional<FGameSettings> Settings = Newgame_Control();
            ASSERT_TRUE(Settings);
            EXPECT_EQ(Settings->HumanCount, 2);
            OldGameBridge::StartNewGame(*Settings);
        },
        {Human, Ok, FirstWizard, Enter, FirstRace, FirstBanner, FirstWizard, SecondWizard, Enter, SecondRace, FirstBanner, SecondBanner});
    EXPECT_EQ(_person_count, 2);
    EXPECT_EQ(OldGameBridge::ReadSettings().HumanCount, 2);
    EXPECT_EQ(OldGameBridge::ReadSettings().PlayerCount, _num_players);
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
        EXPECT_NE(OldGameBridge::LoadGame(3), MOM_NO_ERROR);      // nobody saved there
        ASSERT_EQ(OldGameBridge::LoadGame(OldGameBridge::ContinueSlot), MOM_NO_ERROR);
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
    }, {Done, NextTurn, FirstSpell, Enter, Done, NextTurn, FirstSpell}, 40);
    // Each one was asked at the end of the own turn.
    EXPECT_GT(_players[0].researching_spell_idx, 0);
    EXPECT_GT(_players[1].researching_spell_idx, 0);
    EXPECT_NE(_players[0].researching_spell_idx, _players[1].researching_spell_idx);

    // Nobody sees the results of the other one: nothing is shown before the popup.
    _players[0].research_cost_remaining = 1;
    _players[1].research_cost_remaining = 1;
    const int FirstResearch = _players[0].researching_spell_idx;
    const int SecondResearch = _players[1].researching_spell_idx;
    const std::string Calculation = FOldGame::UseWindows([] { Next_Turn_Proc(); }, {});
    EXPECT_EQ(Calculation, "");
    EXPECT_EQ(_players[0].researching_spell_idx, FirstResearch);
    EXPECT_EQ(_players[0].research_cost_remaining, 0);
    FOldGame::UseWindows([] { Start_Turn_Of_First_Person(); }, {Enter, FInput{27}, FInput{27}, FInput{27}, FirstSpell, FirstSpell, FirstSpell});
    EXPECT_NE(_players[0].researching_spell_idx, FirstResearch);
    EXPECT_EQ(_players[1].researching_spell_idx, SecondResearch);
    FOldGame::UseWindows([] { EXPECT_TRUE(Pass_Seat_To_Next_Person()); }, {Enter, FInput{27}, FInput{27}, FInput{27}, FirstSpell, FirstSpell, FirstSpell});
    EXPECT_NE(_players[1].researching_spell_idx, SecondResearch);
    FOldGame::UseWindows([] { EXPECT_FALSE(Pass_Seat_To_Next_Person()); }, {});
    Start_Hotseat(1);
}
