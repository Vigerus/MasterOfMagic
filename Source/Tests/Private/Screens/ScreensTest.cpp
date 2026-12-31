#include <sstream>
#include <string>

#include <gtest/gtest.h>

#include "MOM_DAT.h"

#include "ArmyList.h"
#include "CityList.h"
#include "CityScr.h"
#include "Explore.h"
#include "Hotseat.h"
#include "KnownWorld.h"
#include "LOADSAVE.h"
#include "LoadScr.h"
#include "MagicScr.h"
#include "MainScr.h"
#include "MainScr_Maps.h"
#include "Fonts.h"
#include "Graphics.h"
#include "VideoPages.h"
#include "WZD_o059.h"

#include "Support/ExpectedText.h"
#include "Support/Hash.h"
#include "Support/OldGame.h"

TEST(FScreens, SamePictureAsBefore)
{
    SKIP_WITHOUT_OLD_GAME();

    FOldGame::StartNewWorld(12345);
    for(int Turn = 0; Turn < 20; Turn++)
    {
        FOldGame::PlayTurn();
    }

    std::ostringstream Text;
    Text << "main " << ToHex(FOldGame::CaptureScreen(Main_Screen, true)) << "\n";
    Text << "armies " << ToHex(FOldGame::CaptureScreen(ArmyList_Screen)) << "\n";
    Text << "cities " << ToHex(FOldGame::CaptureScreen(CityList_Screen)) << "\n";
    Text << "magic " << ToHex(FOldGame::CaptureScreen(Magic_Screen)) << "\n";
    _city_idx = 0;
    Text << "city " << ToHex(FOldGame::CaptureScreen(City_Screen)) << "\n";

    CheckExpectedText("Screens", Text.str());
}


TEST(FScreens, SquaresOutOfSightAreDark)
{
    SKIP_WITHOUT_OLD_GAME();

    FOldGame::StartNewWorld(12345);
    const s_FORTRESS & Fortress = _FORTRESSES[0];
    Set_Square_Explored_Flags_Range(Fortress.wx, Fortress.wy, Fortress.wp, 4);
    Update_Scouted_And_Contacted();

    constexpr uint8_t Color = 20;
    Load_Palette(0, ST_UNDEFINED, ST_NULL);
    Set_Page_Off();
    Fill(SCREEN_XMIN, SCREEN_YMIN, SCREEN_XMAX, SCREEN_YMAX, Color);
    Darken_Map_Out_Of_Sight(MAP_SCREEN_X, MAP_SCREEN_Y, MAP_WIDTH, MAP_HEIGHT, static_cast<int16_t>(Fortress.wx - (MAP_WIDTH / 2)),
        static_cast<int16_t>(Fortress.wy - (MAP_HEIGHT / 2)), Fortress.wp);
    const auto IsDark = [](int DistanceX)
    {
        const int X = MAP_SCREEN_X + ((MAP_WIDTH / 2) + DistanceX) * SQUARE_WIDTH;
        const int Y = MAP_SCREEN_Y + (MAP_HEIGHT / 2) * SQUARE_HEIGHT;
        return current_video_page[(Y * SCREEN_WIDTH) + X] != Color;
    };
    EXPECT_FALSE(IsDark(0));
    EXPECT_FALSE(IsDark(2));        // the town sees two squares
    EXPECT_TRUE(IsDark(3));
    EXPECT_TRUE(IsDark(-3));
    EXPECT_FALSE(IsDark(5));        // not explored, that is black anyway
}


TEST(FScreens, UnitSeenThisTurnStaysOnTheMap)
{
    SKIP_WITHOUT_OLD_GAME();

    FOldGame::StartNewWorld(12345);
    const s_FORTRESS & Fortress = _FORTRESSES[0];
    Set_Square_Explored_Flags_Range(Fortress.wx, Fortress.wy, Fortress.wp, 5);
    const auto FindUnitOf = [](int Player)
    {
        int Unit = 0;
        while(_UNITS[Unit].owner_idx != Player)
        {
            Unit++;
        }
        return Unit;
    };
    s_UNIT & Own = _UNITS[FindUnitOf(0)];
    const int Other = FindUnitOf(1);
    _UNITS[Other].wx = static_cast<int8_t>(Fortress.wx + 4);
    _UNITS[Other].wy = static_cast<int8_t>(Fortress.wy);
    _UNITS[Other].wp = static_cast<int8_t>(Fortress.wp);
    const auto IsOnMap = [&]
    {
        Update_Scouted_And_Contacted();
        Set_Unit_Draw_Priority();
        Set_Entities_On_Map_Window(static_cast<int16_t>(Fortress.wx - (MAP_WIDTH / 2)), static_cast<int16_t>(Fortress.wy - (MAP_HEIGHT / 2)), Fortress.wp);
        return entities_on_movement_map[((MAP_HEIGHT / 2) * MAP_WIDTH) + (MAP_WIDTH / 2) + 4] == Other;
    };

    EXPECT_FALSE(IsOnMap());
    Own.wx = static_cast<int8_t>(Fortress.wx + 3);
    EXPECT_TRUE(IsOnMap());
    Own.wx = static_cast<int8_t>(Fortress.wx);
    EXPECT_TRUE(IsOnMap());
    Forget_Squares_Seen_Before();       // the next turn
    EXPECT_FALSE(IsOnMap());
}


TEST(FScreens, UnitSeenEarlierStaysWhereItWasSeenLast)
{
    SKIP_WITHOUT_OLD_GAME();

    FOldGame::StartNewWorld(12345);
    const s_FORTRESS & Fortress = _FORTRESSES[0];
    Set_Square_Explored_Flags_Range(Fortress.wx, Fortress.wy, Fortress.wp, 5);
    Update_Scouted_And_Contacted();
    int Other = 0;
    while(_UNITS[Other].owner_idx != 1)
    {
        Other++;
    }
    const auto MoveTo = [&](int DistanceX, int DistanceY)
    {
        _UNITS[Other].wx = static_cast<int8_t>(Fortress.wx + DistanceX);
        _UNITS[Other].wy = static_cast<int8_t>(Fortress.wy + DistanceY);
        _UNITS[Other].wp = static_cast<int8_t>(Fortress.wp);
    };
    const auto IsDrawnAt = [&](int DistanceX, int DistanceY)
    {
        constexpr uint8_t Color = 20;
        Set_Page_Off();
        Fill(SCREEN_XMIN, SCREEN_YMIN, SCREEN_XMAX, SCREEN_YMAX, Color);
        Draw_Seen_Units(MAP_SCREEN_X, MAP_SCREEN_Y, MAP_WIDTH, MAP_HEIGHT, static_cast<int16_t>(Fortress.wx - (MAP_WIDTH / 2)),
            static_cast<int16_t>(Fortress.wy - (MAP_HEIGHT / 2)), Fortress.wp);
        const int X = MAP_SCREEN_X + ((MAP_WIDTH / 2) + DistanceX) * SQUARE_WIDTH + 2;
        const int Y = MAP_SCREEN_Y + ((MAP_HEIGHT / 2) + DistanceY) * SQUARE_HEIGHT + 2;
        return current_video_page[(Y * SCREEN_WIDTH) + X] != Color;
    };

    // Seen at 4, then nobody looks there any more, and the unit moves on.
    MoveTo(4, 0);
    Set_Square_Scouted(static_cast<int16_t>(Fortress.wx + 4), Fortress.wy, Fortress.wp);
    Remember_What_Is_In_Sight();
    Update_Scouted_And_Contacted();
    Forget_Squares_Seen_Before();
    MoveTo(0, 4);
    Update_Scouted_And_Contacted();
    EXPECT_TRUE(IsDrawnAt(4, 0));
    EXPECT_FALSE(IsDrawnAt(0, 4));

    Save_SAVE_GAM(7);
    Save_People(7);
    Load_SAVE_GAM(7);
    Load_People(7);
    Loaded_Game_Update();
    Forget_Squares_Seen_Before();
    EXPECT_TRUE(IsDrawnAt(4, 0));

    // Seen somewhere else: recognized, also after loading.
    Set_Square_Scouted(Fortress.wx, static_cast<int16_t>(Fortress.wy + 4), Fortress.wp);
    Remember_What_Is_In_Sight();
    Update_Scouted_And_Contacted();
    Forget_Squares_Seen_Before();
    EXPECT_FALSE(IsDrawnAt(4, 0));
    EXPECT_TRUE(IsDrawnAt(0, 4));

    // Somebody looks, and it is gone.
    MoveTo(4, 0);
    Set_Square_Scouted(Fortress.wx, static_cast<int16_t>(Fortress.wy + 4), Fortress.wp);
    Remember_What_Is_In_Sight();
    Update_Scouted_And_Contacted();
    Forget_Squares_Seen_Before();
    EXPECT_FALSE(IsDrawnAt(0, 4));
}
