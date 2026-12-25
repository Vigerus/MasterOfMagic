// What each building of every town would bring and who needs it, and what is left after buying and selling, in real worlds, also with what is
// rare in a game, as the old code gave it before it was replaced.
// The worlds come from AddWhatIsRare(): when that changes on purpose, the expected files have to be written again.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "Buildings.h"
#include "OldGameBridge.h"
#include "OldGameTowns.h"
#include "TownDefs.h"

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

constexpr int FinishedAgain = 3;        // building status of one that was removed and finished in the same turn
constexpr int NeitherYesNorNo = -52;    // sold_building in the first turn of a new world

class FTownsTradeTest : public TownFakes::FOldWorldTest
{
protected:
    void TradeInAllTowns()
    {
        for(int Slot = 0; Slot < _cities; Slot++)
        {
            BuyProduct(Slot);
            SellBuildings(Slot);
            TownCount++;
        }
        EXPECT_TRUE(OldGameBridge::AreTownsInStep());
    }

    // Not only what the owner can pay: a computer player does not look closely, and a late message opens the wrong town.
    void BuyProduct(int Slot)
    {
        s_CITY & City = _CITIES[Slot];
        if(Maybe(10))
        {
            City.construction = static_cast<int16_t>(ToIndex(Maybe(50) ? EBuilding::Auto : EBuilding::TradeGoods));
        }
        else if(Maybe(5))
        {
            City.Prod_Accu = -9000;     // so dear that the price does not fit into 16 bits
        }
        const bool bIsOfSomebodyElse = (City.owner_idx == NEUTRAL_PLAYER_IDX) || Maybe(10);
        const int Player = bIsOfSomebodyElse ? HUMAN_PLAYER_IDX : static_cast<int>(City.owner_idx);
        const int Gold = _players[Player].gold_reserve;
        OldGameBridge::Buy(Player, Slot);
        const int Left = _players[Player].gold_reserve;
        BoughtCount += (Left != Gold) ? 1 : 0;
        NotPaidCount += ((Left < 0) && (Left < Gold)) ? 1 : 0;
        WriteDown(Slot);
        _players[Player].gold_reserve = static_cast<int16_t>(Gold);
    }

    void SellBuildings(int Slot)
    {
        s_CITY & City = _CITIES[Slot];
        if(City.construction < ToIndex(EBuilding::Barracks))
        {
            City.construction = static_cast<int16_t>(ToIndex(EBuilding::Housing));      // the old code looks up what "nothing chosen" needs, too
        }
        City.sold_building = static_cast<int8_t>(Maybe(20) ? NeitherYesNorNo : ST_FALSE);
        for(int Building = ToIndex(EBuilding::Barracks); Building < NUM_BUILDINGS; Building++)
        {
            if((City.bldg_status[Building] == bs_Built) && Maybe(5))
            {
                City.bldg_status[Building] = FinishedAgain;
            }
        }
        for(int Building = ToIndex(EBuilding::Barracks); Building < NUM_BUILDINGS; Building++)
        {
            if(City.bldg_status[Building] < bs_Built)
            {
                continue;       // not in the picture, so there is nothing to click
            }
            const FSellAnswer Answer = OldGameBridge::CanSell(Slot, Building);
            Numbers.insert(Numbers.end(), {static_cast<int>(Answer.Result), ToIndex(Answer.NeededBy), Answer.Gold});
            const bool bCanBeSold = (Answer.Result == ESellResult::Possible) || (Answer.Result == ESellResult::NeededByProduct);
            NeededCount += (Answer.Result == ESellResult::NeededByBuilding) ? 1 : 0;
            NeededByProductCount += (Answer.Result == ESellResult::NeededByProduct) ? 1 : 0;
            FirstTurnCount += (bCanBeSold && (City.owner_idx == HUMAN_PLAYER_IDX) && (City.sold_building == NeitherYesNorNo)) ? 1 : 0;
            FinishedAgainCount += (bCanBeSold && (City.bldg_status[Building] == FinishedAgain)) ? 1 : 0;
            if(bCanBeSold && Maybe((Answer.Result == ESellResult::NeededByProduct) ? 60 : 20))
            {
                OldGameBridge::Sell(Slot, Building);
                EXPECT_EQ(static_cast<int>(City.bldg_status[Building]), bs_Removed);
                EXPECT_EQ(static_cast<int>(City.sold_building), ST_TRUE);
                SoldCount++;
                WriteDown(Slot);
                City.sold_building = ST_FALSE;
            }
        }
    }

    void WriteDown(int Slot)
    {
        const s_CITY & City = _CITIES[Slot];
        const s_CITY_QUEUE & Queue = _city_queues[Slot];
        std::transform(_players, _players + _num_players, std::back_inserter(Numbers), [](const s_WIZARD & Wizard) { return static_cast<int>(Wizard.gold_reserve); });
        Numbers.insert(Numbers.end(), {City.construction, City.Prod_Accu, City.population, City.farmer_count, City.food_units, City.production_units,
            City.gold_units, City.building_maintenance, City.mana_units, City.research_units, City.bldg_cnt, City.sold_building});
        Numbers.insert(Numbers.end(), std::begin(City.bldg_status), std::end(City.bldg_status));
        Numbers.push_back(Queue.count);
        Numbers.insert(Numbers.end(), Queue.products, Queue.products + Queue.count);
    }

    std::string TakeHash()
    {
        std::ostringstream Text;
        Text << "towns " << TownCount << " sold " << SoldCount << " bought " << BoughtCount << " " << ToHex(HashBytes(Numbers.data(), Numbers.size() * sizeof(int)));
        Numbers.clear();
        return Text.str();
    }

    std::vector<int> Numbers;
    int TownCount = 0;
    int BoughtCount = 0;
    int NotPaidCount = 0;
    int SoldCount = 0;
    int NeededCount = 0;
    int NeededByProductCount = 0;
    int FinishedAgainCount = 0;
    int FirstTurnCount = 0;
};

} // namespace


TEST_P(FTownsTradeTest, IsAsTheOldCodeHadIt)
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
            TradeInAllTowns();
            for(int World = 0; World < RareWorldCount; World++)
            {
                AddWhatIsRare();
                TradeInAllTowns();
            }
            Text << "turn " << Turn << " " << TakeHash() << "\n";
            FOldGame::RestoreSnapshot();
            grand_vizier = ST_FALSE;
            Reset_City_Area_Bitfields();
        }
        FOldGame::PlayTurn();
    }
    CheckExpectedText("TownsTrade" + std::to_string(GetParam()), Text.str());

    EXPECT_GT(BoughtCount, 100);
    EXPECT_GT(NotPaidCount, 20);
    EXPECT_GT(SoldCount, 100);
    EXPECT_GT(NeededCount, 100);
    EXPECT_GT(NeededByProductCount, 20);
    EXPECT_GT(FinishedAgainCount, 20);
    EXPECT_GT(FirstTurnCount, 20);
}

INSTANTIATE_TEST_SUITE_P(Seeds, FTownsTradeTest, testing::Values(12345, 777, 42));
