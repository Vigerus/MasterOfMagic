/*
    City Production Queue

    The last product of a queue is what the city does when everything above it is done: Trade Goods, Housing or Repeat.
    A human city's 'construction' is always the first product of its queue.
*/

#ifndef CITYQUEUE_H
#define CITYQUEUE_H

#include "../../MoX/src/MOM_DAT.h"
#include "../../MoX/src/MOX_TYPE.h"



#ifdef __cplusplus
extern "C" {
#endif



/* with the city's buildings and the first 'queued_count' products of 'queue' */
int16_t City_Can_Produce(int16_t city_idx, int16_t product_idx, const struct s_CITY_QUEUE * queue, int16_t queued_count);

/* editing a queue */
int16_t City_Queue_Add(struct s_CITY_QUEUE * queue, int16_t product_idx);
void City_Queue_Remove(struct s_CITY_QUEUE * queue, int16_t queue_idx);
void City_Queue_Toggle_Last(struct s_CITY_QUEUE * queue);
int16_t City_Queue_Remove_Unavailable(struct s_CITY_QUEUE * queue, int16_t city_idx);

/* the queue of a city */
void City_Queue_Sync(int16_t city_idx);
void City_Queue_Assign(int16_t city_idx, const struct s_CITY_QUEUE * queue);
void City_Queue_Next(int16_t city_idx);
void City_Queue_Skip(int16_t city_idx);
void City_Queue_Refresh(int16_t city_idx);



#ifdef __cplusplus
}
#endif



#endif /* CITYQUEUE_H */
