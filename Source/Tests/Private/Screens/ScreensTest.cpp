#include <sstream>
#include <string>

#include <gtest/gtest.h>

#include "MOM_DAT.h"

#include "ArmyList.h"
#include "CityList.h"
#include "CityScr.h"
#include "MagicScr.h"
#include "MainScr.h"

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
