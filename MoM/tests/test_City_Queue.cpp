#include <gtest/gtest.h>
#include <cstring>

#ifdef __cplusplus
extern "C" {
#endif
#include "../src/CityQueue.h"
#include "../src/UNITTYPE.h"
#include "../../MoX/src/MOM_DAT.h"
#ifdef __cplusplus
}
#endif

static const int16_t UNIT = 135;

static struct s_CITY_QUEUE Queue(std::initializer_list<int16_t> products)
{
    struct s_CITY_QUEUE queue = { 0, { 0 } };
    for(int16_t product : products)
    {
        queue.products[queue.count++] = product;
    }
    return queue;
}

static void Expect_Queue(const struct s_CITY_QUEUE & queue, std::initializer_list<int16_t> products)
{
    ASSERT_EQ(queue.count, (int16_t)products.size());
    int itr = 0;
    for(int16_t product : products)
    {
        EXPECT_EQ(queue.products[itr], product) << "row " << itr;
        itr++;
    }
}

TEST(City_Queue_test, AddsAboveLast)
{
    struct s_CITY_QUEUE queue = Queue({ bt_Housing });
    EXPECT_EQ(City_Queue_Add(&queue, bt_Smithy), ST_TRUE);
    EXPECT_EQ(City_Queue_Add(&queue, UNIT), ST_TRUE);
    Expect_Queue(queue, { bt_Smithy, UNIT, bt_Housing });
}

TEST(City_Queue_test, RefusesWhenFull)
{
    struct s_CITY_QUEUE queue = Queue({ bt_Housing });
    while(queue.count < CITY_QUEUE_SIZE)
    {
        ASSERT_EQ(City_Queue_Add(&queue, UNIT), ST_TRUE);
    }
    EXPECT_EQ(City_Queue_Add(&queue, UNIT), ST_FALSE);
    EXPECT_EQ(queue.products[(CITY_QUEUE_SIZE - 1)], bt_Housing);
}

TEST(City_Queue_test, LastOffersRepeatOnlyAfterUnit)
{
    struct s_CITY_QUEUE queue = Queue({ bt_Smithy, bt_TradeGoods });
    City_Queue_Toggle_Last(&queue);
    Expect_Queue(queue, { bt_Smithy, bt_Housing });
    City_Queue_Toggle_Last(&queue);
    Expect_Queue(queue, { bt_Smithy, bt_TradeGoods });

    queue = Queue({ UNIT, bt_Housing });
    City_Queue_Toggle_Last(&queue);
    Expect_Queue(queue, { UNIT, bt_Repeat });
    City_Queue_Toggle_Last(&queue);
    Expect_Queue(queue, { UNIT, bt_TradeGoods });
}

TEST(City_Queue_test, RepeatBecomesTradeGoodsWithoutUnitAbove)
{
    struct s_CITY_QUEUE queue = Queue({ bt_Smithy, UNIT, bt_Repeat });
    City_Queue_Remove(&queue, 1);
    Expect_Queue(queue, { bt_Smithy, bt_TradeGoods });

    queue = Queue({ UNIT, bt_Repeat });
    City_Queue_Add(&queue, bt_Smithy);
    Expect_Queue(queue, { UNIT, bt_Smithy, bt_TradeGoods });

    queue = Queue({ bt_Smithy, UNIT, bt_Repeat });
    City_Queue_Remove(&queue, 0);
    Expect_Queue(queue, { UNIT, bt_Repeat });
}

TEST(City_Queue_test, NeverRemovesLast)
{
    struct s_CITY_QUEUE queue = Queue({ bt_Housing });
    City_Queue_Remove(&queue, 0);
    Expect_Queue(queue, { bt_Housing });
}

class City_Queue_City_test : public ::testing::Test
{
protected:
    struct s_CITY test_cities[1];
    struct s_CITY * saved_cities = nullptr;
    int16_t saved_grand_vizier = 0;

    void SetUp() override
    {
        saved_cities = _CITIES;
        saved_grand_vizier = grand_vizier;
        memset(test_cities, 0, sizeof(test_cities));
        memset(_city_queues, 0, sizeof(_city_queues));
        _CITIES = &test_cities[0];
        grand_vizier = ST_FALSE;
    }

    void TearDown() override
    {
        _CITIES = saved_cities;
        grand_vizier = saved_grand_vizier;
        memset(_city_queues, 0, sizeof(_city_queues));
    }

    void Sync(int16_t product_idx)
    {
        test_cities[0].construction = product_idx;
        City_Queue_Sync(0);
    }
};

TEST_F(City_Queue_City_test, BuildsQueueFromProduction)
{
    Sync(bt_TradeGoods);
    Expect_Queue(_city_queues[0], { bt_TradeGoods });
    Sync(bt_Smithy);
    Expect_Queue(_city_queues[0], { bt_Smithy, bt_Housing });
    Sync(UNIT);
    Expect_Queue(_city_queues[0], { UNIT, bt_Repeat });
    grand_vizier = ST_TRUE;
    _city_queues[0].count = 0;
    Sync(UNIT);
    Expect_Queue(_city_queues[0], { UNIT, bt_Housing });
}

TEST_F(City_Queue_City_test, KeepsMatchingQueue)
{
    _city_queues[0] = Queue({ bt_Smithy, bt_Shrine, bt_TradeGoods });
    Sync(bt_Smithy);
    Expect_Queue(_city_queues[0], { bt_Smithy, bt_Shrine, bt_TradeGoods });
}

TEST_F(City_Queue_City_test, SkipEndsRepeat)
{
    _city_queues[0] = Queue({ UNIT, bt_Repeat });
    City_Queue_Skip(0);
    Expect_Queue(_city_queues[0], { bt_TradeGoods });
    EXPECT_EQ(test_cities[0].construction, bt_TradeGoods);
}

/* Barracks -> Armory -> Fighters Guild -> Pikemen */
class City_Queue_Unlock_test : public City_Queue_City_test
{
protected:
    static const int16_t PIKEMEN = 212;
    struct s_BLDG_DATA test_bldg_data[NUM_BUILDINGS];
    struct s_BLDG_DATA * saved_bldg_data = nullptr;

    void SetUp() override
    {
        City_Queue_City_test::SetUp();
        saved_bldg_data = bldg_data_table;
        memset(test_bldg_data, 0, sizeof(test_bldg_data));
        test_bldg_data[bt_Armory].reqd_bldg_1 = bt_Barracks;
        test_bldg_data[bt_FightersGuild].reqd_bldg_1 = bt_Armory;
        bldg_data_table = &test_bldg_data[0];
        test_cities[0].race = _unit_type_table[(PIKEMEN - bt_NUM_BUILDINGS)].race_type;
        memset(test_cities[0].bldg_status, bs_NotBuilt, sizeof(test_cities[0].bldg_status));
        test_cities[0].bldg_status[bt_NONE] = bs_Replaced;
    }

    void TearDown() override
    {
        bldg_data_table = saved_bldg_data;
        City_Queue_City_test::TearDown();
    }
};

TEST_F(City_Queue_Unlock_test, QueuedBuildingsUnlock)
{
    struct s_CITY_QUEUE queue = Queue({ bt_Barracks, bt_Armory, bt_FightersGuild, bt_Housing });

    EXPECT_TRUE(City_Can_Produce(0, bt_Barracks, &queue, 0));
    EXPECT_FALSE(City_Can_Produce(0, bt_Barracks, &queue, 1));
    EXPECT_FALSE(City_Can_Produce(0, bt_Armory, &queue, 0));
    EXPECT_TRUE(City_Can_Produce(0, bt_Armory, &queue, 1));
    EXPECT_FALSE(City_Can_Produce(0, PIKEMEN, &queue, 2));
    EXPECT_TRUE(City_Can_Produce(0, PIKEMEN, &queue, 3));
}

TEST_F(City_Queue_Unlock_test, DroppingBuildingDropsDependents)
{
    struct s_CITY_QUEUE queue = Queue({ bt_Barracks, bt_Smithy, bt_Armory, bt_FightersGuild, PIKEMEN, bt_Repeat });

    EXPECT_EQ(City_Queue_Remove_Unavailable(&queue, 0), 0);

    City_Queue_Remove(&queue, 0);
    EXPECT_EQ(City_Queue_Remove_Unavailable(&queue, 0), 3);
    Expect_Queue(queue, { bt_Smithy, bt_TradeGoods });
}

TEST_F(City_Queue_Unlock_test, FinishedBuildingKeepsDependents)
{
    _city_queues[0] = Queue({ bt_Barracks, bt_Armory, bt_Housing });
    test_cities[0].bldg_status[bt_Barracks] = bs_Built;
    City_Queue_Next(0);
    Expect_Queue(_city_queues[0], { bt_Armory, bt_Housing });
    EXPECT_EQ(test_cities[0].construction, bt_Armory);
}
