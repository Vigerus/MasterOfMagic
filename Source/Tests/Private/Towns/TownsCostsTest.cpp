// What products cost in every town, in real worlds, also with what is rare in a game, as the old code gave it before it was replaced.
// The worlds come from AddWhatIsRare(): when that changes on purpose, the expected files have to be written again.

#include <cstddef>
#include <cstdint>
#include <sstream>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "Buildings.h"
#include "OldGameTowns.h"

#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "MOX_DEF.h"

#include "CITYCALC.h"
#include "UNITTYPE.h"

#include "Support/ExpectedText.h"
#include "Support/Hash.h"
#include "Support/OldGame.h"
#include "Towns/TownsOldWorld.h"

namespace
{

class FTownsCostsTest : public TownFakes::FOldWorldTest
{
protected:
    void AskAboutAllTowns()
    {
        for(int Slot = 0; Slot < _cities; Slot++)
        {
            const int Product = _CITIES[Slot].construction;
            if((Slot % 3) == 0)
            {
                AskForAllProducts(Slot);
            }
            // Without a product the old code read the cost from memory before its table.
            if(Product != ToIndex(EBuilding::Auto))
            {
                const int16_t Price = OldGameBridge::GetCostToBuy(Slot);
                Left.push_back(OldGameBridge::GetCostLeft(Slot, Product));
                Prices.push_back(Price);
                PaidCount += (Left.back() == 0) ? 1 : 0;
                for(int Factor = 2; Factor <= 4; Factor++)
                {
                    FactorCounts[static_cast<size_t>(Factor)] += ((Price > 0) && (Price == Left.back() * Factor)) ? 1 : 0;
                }
            }
            TownCount++;
        }
    }

    void AskForAllProducts(int Slot)
    {
        for(int Product = ToIndex(EBuilding::None); Product < ToIndex(EBuilding::ProductCount); Product++)
        {
            if((Product < NUM_BUILDINGS) || (Product >= ToIndex(EBuilding::FirstUnit)))
            {
                const int16_t Cost = OldGameBridge::GetCost(Slot, Product);
                Costs.push_back(Cost);
                const bool bIsUnit = (Product >= ToIndex(EBuilding::FirstUnit));
                CheaperCount += (bIsUnit && (Cost < _unit_type_table[Product - ToIndex(EBuilding::FirstUnit)].cost)) ? 1 : 0;
            }
        }
    }

    static std::string TakeHash(std::vector<int16_t> & Numbers)
    {
        const std::string Hash = ToHex(HashBytes(Numbers.data(), Numbers.size() * sizeof(int16_t)));
        Numbers.clear();
        return Hash;
    }

    std::string TakeHashes()
    {
        std::ostringstream Text;
        Text << "towns " << TownCount << " costs " << TakeHash(Costs) << " left " << TakeHash(Left) << " prices " << TakeHash(Prices);
        TownCount = 0;
        return Text.str();
    }

    std::vector<int16_t> Costs;
    std::vector<int16_t> Left;
    std::vector<int16_t> Prices;
    int TownCount = 0;
    int CheaperCount = 0;
    int PaidCount = 0;
    int FactorCounts[5] = {};
};

} // namespace


TEST_P(FTownsCostsTest, AreAsTheOldCodeGaveThem)
{
    SKIP_WITHOUT_OLD_GAME();
    constexpr int TurnCount = 60;
    constexpr int TurnsPerLine = 5;
    constexpr int RareWorldCount = 4;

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
    CheckExpectedText("TownsCosts" + std::to_string(GetParam()), Text.str());

    EXPECT_GT(CheaperCount, 1000);
    EXPECT_GT(PaidCount, 50);
    EXPECT_GT(FactorCounts[2], 50);
    EXPECT_GT(FactorCounts[3], 50);
    EXPECT_GT(FactorCounts[4], 50);
}

INSTANTIATE_TEST_SUITE_P(Seeds, FTownsCostsTest, testing::Values(12345, 777, 42));
