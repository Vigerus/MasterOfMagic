// What every town can produce, in real worlds, also with what is rare in a game, and what becomes of a queue when it is edited, or when the
// town loses buildings, as the old code gave it before it was replaced.
// The worlds come from AddWhatIsRare(): when that changes on purpose, the expected files have to be written again.

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <sstream>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "Buildings.h"
#include "OldGameTowns.h"
#include "UnitTypes.h"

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

class FTownsQueueTest : public TownFakes::FOldWorldTest
{
protected:
    void AskAboutAllTowns()
    {
        for(int Slot = 0; Slot < _cities; Slot++)
        {
            AskForAllProducts(Slot, 0);
            AskForAllProducts(Slot, std::max(_city_queues[Slot].count - 1, 0));
            for(int Building = ToIndex(EBuilding::Barracks); Building < NUM_BUILDINGS; Building++)
            {
                const bool bHasLand = OldGameBridge::HasLandFor(Slot, Building);
                Lands.push_back(static_cast<int16_t>(bHasLand));
                NoLandCount += bHasLand ? 0 : 1;
            }
            TownCount++;
        }
        for(int Slot = 0; Slot < _cities; Slot += 3)
        {
            EditQueue(Slot);
        }
    }

    void AskForAllProducts(int Slot, int QueuedCount)
    {
        for(int Product = ToIndex(EBuilding::Barracks); Product < ToIndex(EBuilding::ProductCount); Product++)
        {
            const bool bIsUnit = (Product >= ToIndex(EBuilding::FirstUnit) + ToIndex(EUnitType::Trireme));
            if((Product < NUM_BUILDINGS) || bIsUnit)
            {
                const bool bIsPossible = OldGameBridge::CanProduce(Slot, Product, _city_queues[Slot], QueuedCount);
                Possible.push_back(static_cast<int16_t>(bIsPossible));
                PossibleCount += bIsPossible ? 1 : 0;
            }
        }
    }

    // As a person does in the production window. In between the town loses buildings, and its product changes without the queue.
    void EditQueue(int Slot)
    {
        constexpr int StepCount = 30;
        _CITIES[Slot].owner_idx = HUMAN_PLAYER_IDX;
        OldGameBridge::DropImpossibleProducts(Slot);
        s_CITY_QUEUE Queue = _city_queues[Slot];
        const int AddPercent = 30 + Pick(60);
        for(int Step = 0; Step < StepCount; Step++)
        {
            if(Maybe(AddPercent))
            {
                const int Product = PickNext(Slot, Queue);
                if(Product == ToIndex(EBuilding::None))
                {
                    continue;
                }
                const bool bIsAdded = OldGameBridge::AddToQueue(Queue, Product);
                Queues.push_back(static_cast<int16_t>(bIsAdded));
                RefusedCount += bIsAdded ? 0 : 1;
            }
            else if(Maybe(40))
            {
                const int Place = Pick(Queue.count);
                OldGameBridge::RemoveFromQueue(Queue, Place);
                WriteDown(Queue);
                OldGameBridge::RemoveImpossible(Queue, Slot);
            }
            else if(Maybe(60))
            {
                OldGameBridge::ChangeLastInQueue(Queue);
            }
            else
            {
                LoseBuildings(Slot, Queue);
            }
            WriteDown(Queue);
        }
        if(_CITIES[Slot].population > 0)
        {
            OldGameBridge::SetQueue(Slot, Queue);
            WriteDown(_city_queues[Slot]);
            for(const int Number : {static_cast<int>(_CITIES[Slot].construction), static_cast<int>(_CITIES[Slot].gold_units), static_cast<int>(_CITIES[Slot].production_units)})
            {
                Queues.push_back(static_cast<int16_t>(Number));
            }
        }
        EXPECT_TRUE(OldGameBridge::AreTownsInStep());
    }

    // Something the town can produce after all that is in the queue. None when that is hard to find.
    int PickNext(int Slot, const s_CITY_QUEUE & Queue)
    {
        for(int Attempt = 0; Attempt < 100; Attempt++)
        {
            const int Product = Maybe(70) ? (ToIndex(EBuilding::Barracks) + Pick(NUM_BUILDINGS - ToIndex(EBuilding::Barracks)))
                : (ToIndex(EBuilding::FirstUnit) + ToIndex(EUnitType::Trireme) + Pick(ToIndex(EUnitType::MagicSpirit) - ToIndex(EUnitType::Trireme)));
            if(OldGameBridge::CanProduce(Slot, Product, Queue, Queue.count - 1))
            {
                return Product;
            }
        }
        return ToIndex(EBuilding::None);
    }

    void LoseBuildings(int Slot, s_CITY_QUEUE & Queue)
    {
        _city_queues[Slot] = Queue;
        _CITIES[Slot].construction = Queue.products[0];
        if(Maybe(25))
        {
            constexpr std::array Others = {ToIndex(EBuilding::TradeGoods), ToIndex(EBuilding::Housing), ToIndex(EBuilding::Auto), ToIndex(EBuilding::Library),
                ToIndex(EBuilding::FirstUnit) + ToIndex(EUnitType::Trireme)};
            _CITIES[Slot].construction = static_cast<int16_t>(Others[static_cast<size_t>(Pick(static_cast<int>(Others.size())))]);
            _city_queues[Slot].count = static_cast<int16_t>(Maybe(50) ? 0 : static_cast<int>(Queue.count));
        }
        for(int Count = Pick(4); Count > 0; Count--)
        {
            const int Building = ToIndex(EBuilding::Barracks) + Pick(NUM_BUILDINGS - ToIndex(EBuilding::Barracks));
            _CITIES[Slot].bldg_status[Building] = static_cast<int8_t>(Maybe(70) ? bs_Removed : bs_Built);
        }
        OldGameBridge::SynchronizeQueue(Slot);
        const int Count = _city_queues[Slot].count;
        WriteDown(_city_queues[Slot]);
        OldGameBridge::DropImpossibleProducts(Slot);
        DroppedCount += Count - _city_queues[Slot].count;
        Queue = _city_queues[Slot];
        Queues.push_back(_CITIES[Slot].construction);
    }

    void WriteDown(const s_CITY_QUEUE & Queue)
    {
        Queues.push_back(Queue.count);
        Queues.insert(Queues.end(), Queue.products, Queue.products + Queue.count);
        LengthCounts[static_cast<size_t>(Queue.count)]++;
        RepeatCount += (Queue.products[Queue.count - 1] == ToIndex(EBuilding::Repeat)) ? 1 : 0;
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
        Text << "towns " << TownCount << " possible " << PossibleCount << " " << TakeHash(Possible) << " land " << TakeHash(Lands) << " queues " << TakeHash(Queues);
        TownCount = 0;
        PossibleCount = 0;
        return Text.str();
    }

    std::vector<int16_t> Possible;
    std::vector<int16_t> Lands;
    std::vector<int16_t> Queues;
    int TownCount = 0;
    int PossibleCount = 0;
    int NoLandCount = 0;
    int RefusedCount = 0;
    int DroppedCount = 0;
    int RepeatCount = 0;
    std::array<int, CITY_QUEUE_SIZE + 1> LengthCounts = {};
};

} // namespace


TEST_P(FTownsQueueTest, IsAsTheOldCodeHadIt)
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
    CheckExpectedText("TownsQueue" + std::to_string(GetParam()), Text.str());

    EXPECT_GT(NoLandCount, 100);
    EXPECT_GT(RefusedCount, 100);
    EXPECT_GT(DroppedCount, 100);
    EXPECT_GT(RepeatCount, 100);
    EXPECT_EQ(LengthCounts[0], 0);
    EXPECT_GT(*std::min_element(LengthCounts.begin() + 1, LengthCounts.end()), 50);
}

INSTANTIATE_TEST_SUITE_P(Seeds, FTownsQueueTest, testing::Values(12345, 777, 42));
