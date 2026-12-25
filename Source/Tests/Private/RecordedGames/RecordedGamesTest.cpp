#include <sstream>
#include <string>

#include <gtest/gtest.h>

#include "OldGameBridge.h"
#include "OldGameHeroes.h"
#include "OldGameItems.h"
#include "OldGameLairs.h"
#include "OldGameUnits.h"

#include "Support/ExpectedText.h"
#include "Support/OldGame.h"

// A world from a seed, played for some turns by the computer players, must come out exactly as before.
class FRecordedGame : public testing::TestWithParam<int>
{
};

TEST_P(FRecordedGame, SameWorldAsBefore)
{
    SKIP_WITHOUT_OLD_GAME();

    const int Seed = GetParam();
    constexpr int TurnCount = 60;

    FOldGame::StartNewWorld(static_cast<uint32_t>(Seed));

    std::ostringstream Text;
    Text << FOldGame::DescribeWorld();
    for(int Turn = 1; Turn <= TurnCount; Turn++)
    {
        FOldGame::PlayTurn();
        ASSERT_TRUE(OldGameBridge::AreWizardsInStep()) << "after turn " << Turn;
        ASSERT_TRUE(OldGameBridge::AreLairsInStep()) << "after turn " << Turn;
        ASSERT_TRUE(OldGameBridge::AreHeroesInStep()) << "after turn " << Turn;
        ASSERT_TRUE(OldGameBridge::AreItemsInStep()) << "after turn " << Turn;
        ASSERT_TRUE(OldGameBridge::AreUnitsInStep()) << "after turn " << Turn;
        ASSERT_TRUE(OldGameBridge::AreTownsInStep()) << "after turn " << Turn;
        if((Turn % 10) == 0)
        {
            Text << "\n" << FOldGame::DescribeWorld();
        }
    }

    CheckExpectedText("RecordedGame" + std::to_string(Seed), Text.str());
}

INSTANTIATE_TEST_SUITE_P(Seeds, FRecordedGame, testing::Values(12345, 777, 42));
