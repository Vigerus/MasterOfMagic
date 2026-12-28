#include <algorithm>
#include <sstream>
#include <string>

#include <gtest/gtest.h>

#include "MOM_DAT.h"

#include "ArmyList.h"
#include "CityList.h"
#include "CityScr.h"
#include "Explore.h"
#include "MagicScr.h"
#include "MainScr.h"
#include "MainScr_Maps.h"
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


TEST(FScreens, SquaresOutOfSightAreDithered)
{
    SKIP_WITHOUT_OLD_GAME();

    FOldGame::StartNewWorld(12345);
    const s_FORTRESS & Fortress = _FORTRESSES[0];
    Set_Square_Explored_Flags_Range(Fortress.wx, Fortress.wy, Fortress.wp, 4);
    Update_Scouted_And_Contacted();

    // Only the masks, on a page without black
    constexpr uint8_t Color = 5;
    const int MapX = Fortress.wx - (MAP_WIDTH / 2);
    const int MapY = Fortress.wy - (MAP_HEIGHT / 2);
    Set_Page_Off();
    Fill(SCREEN_XMIN, SCREEN_YMIN, SCREEN_XMAX, SCREEN_YMAX, Color);
    Redraw_Map_Unexplored_Area(MAP_SCREEN_X, MAP_SCREEN_Y, MAP_WIDTH, MAP_HEIGHT, static_cast<int16_t>(MapX), static_cast<int16_t>(MapY), Fortress.wp);
    const auto CountBlack = [&](int DistanceX)
    {
        const int Left = MAP_SCREEN_X + ((MAP_WIDTH / 2) + DistanceX) * SQUARE_WIDTH;
        const int Top = MAP_SCREEN_Y + (MAP_HEIGHT / 2) * SQUARE_HEIGHT;
        int Count = 0;
        for(int Y = Top; Y < Top + SQUARE_HEIGHT; Y++)
        {
            const uint8_t * Line = current_video_page + (Y * SCREEN_WIDTH) + Left;
            Count += static_cast<int>(std::count(Line, Line + SQUARE_WIDTH, uint8_t{0}));
        }
        return Count;
    };
    EXPECT_EQ(CountBlack(0), 0);
    EXPECT_EQ(CountBlack(2), 0);                                        // the town sees two squares
    EXPECT_EQ(CountBlack(3), SQUARE_WIDTH * SQUARE_HEIGHT / 2);
    EXPECT_EQ(CountBlack(-3), SQUARE_WIDTH * SQUARE_HEIGHT / 2);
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
