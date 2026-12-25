// The numbers of every town in real worlds, also with what is rare in a game, as the old code gave them before it was replaced.
// The worlds come from AddWhatIsRare(): when that changes on purpose, the expected files have to be written again.

#include <array>
#include <cstddef>
#include <cstdint>
#include <sstream>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "ITowns.h"
#include "OldGameBridge.h"
#include "OldGameBridgeHelpers.h"
#include "OldGameTowns.h"
#include "OverlandEnchantmentSet.h"

#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "MOX_DEF.h"

#include "CITYCALC.h"

#include "Support/ExpectedText.h"
#include "Support/Hash.h"
#include "Support/OldGame.h"
#include "Towns/TownsOldWorld.h"

namespace
{

constexpr int QuestionCount = 5;
constexpr std::array<const char *, QuestionCount> QuestionNames = {"rebels", "farmers", "largest", "growth", "output"};

// For each question the answer, and the farmers afterwards
using FNumbers = std::array<std::vector<int>, QuestionCount>;


template<typename TQuestion>
std::vector<int> Ask(int Slot, TQuestion Question)
{
    const s_CITY Before = _CITIES[Slot];
    std::vector<int> Answer = {Question(Slot)};
    Answer.push_back(_CITIES[Slot].farmer_count);
    _CITIES[Slot] = Before;
    return Answer;
}


template<typename TUpdate>
std::vector<int> AskForOutput(int Slot, TUpdate Update)
{
    const s_CITY Before = _CITIES[Slot];
    Update(Slot);
    const s_CITY & City = _CITIES[Slot];
    const std::vector<int> Answer = {City.food_units, City.production_units, City.gold_units, City.building_maintenance, City.research_units, City.mana_units,
        City.farmer_count};
    _CITIES[Slot] = Before;
    return Answer;
}


FNumbers AskModule(int Slot)
{
    return {Ask(Slot, OldGameBridge::CountRebels), Ask(Slot, OldGameBridge::CountMinimumFarmers), Ask(Slot, OldGameBridge::GetMaximumPopulation),
        Ask(Slot, OldGameBridge::GetPopulationGrowth), AskForOutput(Slot, OldGameBridge::UpdateTown)};
}


// The output, from the question that leaves the town as it is
std::vector<int> AskWithoutChanges(int Slot)
{
    const FOverlandEnchantmentSet Enchantments = OldGameBridge::ReadOverlandEnchantments();
    const FTownOutput Output = OldGameBridge::GetSession().GetTowns().CalculateOutput(OldGameBridge::ToTownId(Slot), OldGameBridge::ReadTownInput(Enchantments));
    return {Output.Food, Output.Production, Output.Gold, Output.Upkeep, Output.Research, Output.Power};
}


class FTownsNumbersTest : public TownFakes::FOldWorldTest
{
protected:
    void AskAboutAllTowns()
    {
        for(int Slot = 0; Slot < _cities; Slot++)
        {
            const int Farmers = _CITIES[Slot].farmer_count;
            const FNumbers Answers = AskModule(Slot);
            ASSERT_EQ(AskWithoutChanges(Slot), std::vector<int>(Answers.back().begin(), Answers.back().end() - 1)) << "town " << Slot;
            for(size_t Question = 0; Question < Answers.size(); Question++)
            {
                Numbers[Question].insert(Numbers[Question].end(), Answers[Question].begin(), Answers[Question].end());
                CorrectedCounts[Question] += (Answers[Question].back() != Farmers) ? 1 : 0;
            }
            SharedCount += (City_Area_Square_Is_Shared(_CITIES[Slot].wx, _CITIES[Slot].wy, _CITIES[Slot].wp) != ST_FALSE) ? 1 : 0;
            TownCount++;
        }
    }

    std::string TakeHashes()
    {
        std::ostringstream Text;
        Text << "towns " << TownCount;
        for(size_t Question = 0; Question < Numbers.size(); Question++)
        {
            Text << " " << QuestionNames[Question] << " " << ToHex(HashBytes(Numbers[Question].data(), Numbers[Question].size() * sizeof(int)));
            Numbers[Question].clear();
        }
        TownCount = 0;
        return Text.str();
    }

    FNumbers Numbers;
    std::array<int, QuestionCount> CorrectedCounts = {};
    int TownCount = 0;
    int SharedCount = 0;
};

} // namespace


TEST_P(FTownsNumbersTest, AreAsTheOldCodeGaveThem)
{
    SKIP_WITHOUT_OLD_GAME();
    constexpr int TurnCount = 60;
    constexpr int TurnsPerLine = 5;
    constexpr int RareWorldCount = 4;

    FOldGame::StartNewWorld(static_cast<uint32_t>(GetParam()));
    std::ostringstream Text;
    for(int Turn = 1; Turn <= TurnCount; Turn++)
    {
        SCOPED_TRACE("turn " + std::to_string(Turn));
        FOldGame::TakeSnapshot();
        ASSERT_NO_FATAL_FAILURE(AskAboutAllTowns());
        for(int World = 0; World < RareWorldCount; World++)
        {
            AddWhatIsRare();
            ASSERT_NO_FATAL_FAILURE(AskAboutAllTowns());
        }
        if((Turn % TurnsPerLine) == 0)
        {
            Text << "turn " << Turn << " " << TakeHashes() << "\n";
        }
        FOldGame::RestoreSnapshot();
        grand_vizier = ST_FALSE;
        Reset_City_Area_Bitfields();
        FOldGame::PlayTurn();
    }
    CheckExpectedText("TownsNumbers" + std::to_string(GetParam()), Text.str());

    EXPECT_GT(SharedCount, 500);
    // Only asking for the farmers a town needs, and for its largest size, never changes the farmers.
    EXPECT_GT(CorrectedCounts[0], 500);
    EXPECT_EQ(CorrectedCounts[1], 0);
    EXPECT_EQ(CorrectedCounts[2], 0);
    EXPECT_GT(CorrectedCounts[3], 50);
    EXPECT_GT(CorrectedCounts[4], 500);
}

INSTANTIATE_TEST_SUITE_P(Seeds, FTownsNumbersTest, testing::Values(12345, 777, 42));
