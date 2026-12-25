/*
    City Production Queue
*/

#include "MOM_DAT.h"
#include "MOX_DEF.h"

#include "CityQueue.h"
#include "OldGameTowns.h"



/* The first product is finished. */
void City_Queue_Next(int16_t city_idx)
{
    struct s_CITY_QUEUE * queue = &_city_queues[city_idx];

    if((queue->count != 2) || (queue->products[1] != ToIndex(EBuilding::Repeat)))
    {
        OldGameBridge::RemoveFromQueue(*queue, 0);
    }

    OldGameBridge::RemoveImpossible(*queue, city_idx);

    _CITIES[city_idx].construction = queue->products[0];
}

/* The first product can't be made, not even repeated. */
void City_Queue_Skip(int16_t city_idx)
{
    OldGameBridge::RemoveFromQueue(_city_queues[city_idx], 0);

    _CITIES[city_idx].construction = _city_queues[city_idx].products[0];
}
