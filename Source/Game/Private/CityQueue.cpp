/*
    City Production Queue
*/

#include "MOM_DAT.h"
#include "MOX_BASE.h"
#include "MOX_DEF.h"

#include "ProdScr.h"
#include "RACETYPE.h"
#include "UNITTYPE.h"

#include "CityQueue.h"



static int16_t City_Will_Have_Building(int16_t city_idx, int16_t bldg_idx, const struct s_CITY_QUEUE * queue, int16_t queued_count)
{
    int16_t status = _CITIES[city_idx].bldg_status[bldg_idx];
    int16_t itr = 0;

    for(itr = 0; itr < queued_count; itr++)
    {
        if(queue->products[itr] == bldg_idx)
        {
            return ST_TRUE;
        }
    }

    return ((status == bs_Built) || (status == bs_Replaced));
}

static int16_t City_Can_Build(int16_t city_idx, int16_t bldg_idx, const struct s_CITY_QUEUE * queue, int16_t queued_count)
{
    int16_t city_race = _CITIES[city_idx].race;
    int16_t itr = 0;

    if(City_Will_Have_Building(city_idx, bldg_idx, queue, queued_count))
    {
        return ST_FALSE;
    }

    for(itr = 0; itr < _race_type_table[city_race].cant_build_count; itr++)
    {
        if(_race_type_table[city_race].cant_build[itr] == bldg_idx)
        {
            return ST_FALSE;
        }
    }

    if(!City_Will_Have_Building(city_idx, bldg_data_table[bldg_idx].reqd_bldg_2, queue, queued_count))
    {
        return ST_FALSE;
    }

    if(bldg_data_table[bldg_idx].reqd_bldg_1 > 100)
    {
        return City_Check_Terrain_Requisite(city_idx, bldg_data_table[bldg_idx].reqd_terrain);
    }

    return City_Will_Have_Building(city_idx, bldg_data_table[bldg_idx].reqd_bldg_1, queue, queued_count);
}

static int16_t City_Can_Train(int16_t city_idx, int16_t unit_type, const struct s_CITY_QUEUE * queue, int16_t queued_count)
{
    if(
        (_unit_type_table[unit_type].race_type != _CITIES[city_idx].race)
        &&
        (_unit_type_table[unit_type].race_type != ToIndex(ERace::Any))
    )
    {
        return ST_FALSE;
    }

    return (
        City_Will_Have_Building(city_idx, (uint8_t)_unit_type_table[unit_type].reqd_bldg_1, queue, queued_count)
        &&
        City_Will_Have_Building(city_idx, (uint8_t)_unit_type_table[unit_type].reqd_bldg_2, queue, queued_count)
    );
}

int16_t City_Can_Produce(int16_t city_idx, int16_t product_idx, const struct s_CITY_QUEUE * queue, int16_t queued_count)
{
    if(product_idx >= ToIndex(EBuilding::FirstUnit))
    {
        return City_Can_Train(city_idx, (product_idx - ToIndex(EBuilding::FirstUnit)), queue, queued_count);
    }

    return City_Can_Build(city_idx, product_idx, queue, queued_count);
}


static int16_t City_Queue_Ends_With_Unit(const struct s_CITY_QUEUE * queue)
{
    return ((queue->count > 1) && (queue->products[(queue->count - 2)] >= ToIndex(EBuilding::FirstUnit)));
}

static void City_Queue_Fix_Last(struct s_CITY_QUEUE * queue)
{
    if((queue->products[(queue->count - 1)] == ToIndex(EBuilding::Repeat)) && !City_Queue_Ends_With_Unit(queue))
    {
        queue->products[(queue->count - 1)] = ToIndex(EBuilding::TradeGoods);
    }
}

int16_t City_Queue_Add(struct s_CITY_QUEUE * queue, int16_t product_idx)
{
    if(queue->count == CITY_QUEUE_SIZE)
    {
        return ST_FALSE;
    }

    queue->products[queue->count] = queue->products[(queue->count - 1)];
    queue->products[(queue->count - 1)] = product_idx;
    queue->count++;

    City_Queue_Fix_Last(queue);

    return ST_TRUE;
}

void City_Queue_Remove(struct s_CITY_QUEUE * queue, int16_t queue_idx)
{
    int16_t itr = 0;

    if((queue_idx < 0) || (queue_idx >= (queue->count - 1)))
    {
        return;
    }

    queue->count--;

    for(itr = queue_idx; itr < queue->count; itr++)
    {
        queue->products[itr] = queue->products[(itr + 1)];
    }

    City_Queue_Fix_Last(queue);
}

void City_Queue_Toggle_Last(struct s_CITY_QUEUE * queue)
{
    TOldTownField<int16_t> * last = &queue->products[(queue->count - 1)];

    if(*last == ToIndex(EBuilding::TradeGoods))
    {
        *last = ToIndex(EBuilding::Housing);
    }
    else if((*last == ToIndex(EBuilding::Housing)) && City_Queue_Ends_With_Unit(queue))
    {
        *last = ToIndex(EBuilding::Repeat);
    }
    else
    {
        *last = ToIndex(EBuilding::TradeGoods);
    }
}

/* From the top, so that dropping a building also drops what needs it below. */
int16_t City_Queue_Remove_Unavailable(struct s_CITY_QUEUE * queue, int16_t city_idx)
{
    int16_t removed_count = 0;
    int16_t itr = 0;

    while(itr < (queue->count - 1))
    {
        if(City_Can_Produce(city_idx, queue->products[itr], queue, itr))
        {
            itr++;
        }
        else
        {
            City_Queue_Remove(queue, itr);
            removed_count++;
        }
    }

    return removed_count;
}


/* Rebuilds the queue when it is missing (old save, new city) or something else changed what the city produces. */
void City_Queue_Sync(int16_t city_idx)
{
    struct s_CITY_QUEUE * queue = &_city_queues[city_idx];
    int16_t product_idx = _CITIES[city_idx].construction;

    if((queue->count > 0) && (queue->products[0] == product_idx))
    {
        return;
    }

    queue->count = 1;
    queue->products[0] = ((product_idx == ToIndex(EBuilding::TradeGoods)) ? ToIndex(EBuilding::TradeGoods) : ToIndex(EBuilding::Housing));

    if(product_idx >= ToIndex(EBuilding::Barracks))
    {
        City_Queue_Add(queue, product_idx);

        /* without a queue a city went on training the same unit, except under the Grand Vizier */
        if((product_idx >= ToIndex(EBuilding::FirstUnit)) && (grand_vizier != ST_TRUE))
        {
            queue->products[1] = ToIndex(EBuilding::Repeat);
        }
    }
}

void City_Queue_Assign(int16_t city_idx, const struct s_CITY_QUEUE * queue)
{
    _city_queues[city_idx] = *queue;
    _CITIES[city_idx].construction = queue->products[0];
}

/* The first product is finished. */
void City_Queue_Next(int16_t city_idx)
{
    struct s_CITY_QUEUE * queue = &_city_queues[city_idx];

    if((queue->count != 2) || (queue->products[1] != ToIndex(EBuilding::Repeat)))
    {
        City_Queue_Remove(queue, 0);
    }

    City_Queue_Remove_Unavailable(queue, city_idx);

    _CITIES[city_idx].construction = queue->products[0];
}

/* The first product can't be made, not even repeated. */
void City_Queue_Skip(int16_t city_idx)
{
    City_Queue_Remove(&_city_queues[city_idx], 0);

    _CITIES[city_idx].construction = _city_queues[city_idx].products[0];
}

/* The city lost buildings: drop what it can't make any more. */
void City_Queue_Refresh(int16_t city_idx)
{
    City_Queue_Sync(city_idx);

    if(City_Queue_Remove_Unavailable(&_city_queues[city_idx], city_idx) > 0)
    {
        _CITIES[city_idx].construction = _city_queues[city_idx].products[0];
    }
}
