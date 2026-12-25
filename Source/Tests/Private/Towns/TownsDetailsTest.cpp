// Where the resources of every town come from, in real worlds, also with what is rare in a game, as the old code gave it before it was replaced.
// The worlds come from AddWhatIsRare(): when that changes on purpose, the expected files have to be written again.

#include <array>
#include <cstddef>
#include <cstdint>
#include <sstream>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "ITowns.h"
#include "OldGameTowns.h"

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

struct FResource
{
    ETownResource Resource;
    const char * Name;
    size_t LineCount;
};

constexpr std::array Resources =
{
    FResource{ETownResource::Food, "food", 8}, FResource{ETownResource::Production, "production", 10}, FResource{ETownResource::Gold, "gold", 11},
    FResource{ETownResource::Power, "power", 15}, FResource{ETownResource::Research, "research", 4}
};


class FTownsDetailsTest : public TownFakes::FOldWorldTest
{
protected:
    using FLines = std::array<int16_t, MaximumTownDetails>;

    void AskAboutAllTowns()
    {
        for(int Slot = 0; Slot < _cities; Slot++)
        {
            OldGameBridge::UpdateTown(Slot);        // as the city screen does
            for(size_t Index = 0; Index < Resources.size(); Index++)
            {
                FLines Lines = {};
                OldGameBridge::GetDetails(Slot, Resources[Index].Resource, Lines.data());
                Numbers[Index].insert(Numbers[Index].end(), Lines.begin(), Lines.end());
                for(size_t Line = 0; Line < Lines.size(); Line++)
                {
                    UsedCounts[Index][Line] += (Lines[Line] != 0) ? 1 : 0;
                }
            }
            TownCount++;
        }
    }

    std::string TakeHashes()
    {
        std::ostringstream Text;
        Text << "towns " << TownCount;
        for(size_t Index = 0; Index < Resources.size(); Index++)
        {
            Text << " " << Resources[Index].Name << " " << ToHex(HashBytes(Numbers[Index].data(), Numbers[Index].size() * sizeof(int16_t)));
            Numbers[Index].clear();
        }
        TownCount = 0;
        return Text.str();
    }

    void ExpectEveryLineUsed() const
    {
        for(size_t Index = 0; Index < Resources.size(); Index++)
        {
            for(size_t Line = 0; Line < MaximumTownDetails; Line++)
            {
                EXPECT_EQ(UsedCounts[Index][Line] > 0, Line < Resources[Index].LineCount) << Resources[Index].Name << " line " << Line;
            }
        }
    }

    std::array<std::vector<int16_t>, Resources.size()> Numbers;
    std::array<std::array<int, MaximumTownDetails>, Resources.size()> UsedCounts = {};
    int TownCount = 0;
};

} // namespace


TEST_P(FTownsDetailsTest, AreAsTheOldCodeGaveThem)
{
    SKIP_WITHOUT_OLD_GAME();
    constexpr int TurnCount = 60;
    constexpr int TurnsPerLine = 5;
    constexpr int RareWorldCount = 8;

    FOldGame::StartNewWorld(static_cast<uint32_t>(GetParam()));
    std::ostringstream Text;
    for(int Turn = 1; Turn <= TurnCount; Turn++)
    {
        if((Turn % TurnsPerLine) == 0)
        {
            SCOPED_TRACE("turn " + std::to_string(Turn));
            FOldGame::TakeSnapshot();
            AskAboutAllTowns();
            for(int World = 0; World < RareWorldCount; World++)
            {
                AddWhatIsRare();
                AskAboutAllTowns();
            }
            Text << "turn " << Turn << " " << TakeHashes() << "\n";
            FOldGame::RestoreSnapshot();
            grand_vizier = ST_FALSE;
            Reset_City_Area_Bitfields();
        }
        FOldGame::PlayTurn();
    }
    CheckExpectedText("TownsDetails" + std::to_string(GetParam()), Text.str());
    ExpectEveryLineUsed();
}

INSTANTIATE_TEST_SUITE_P(Seeds, FTownsDetailsTest, testing::Values(12345, 777, 42));
