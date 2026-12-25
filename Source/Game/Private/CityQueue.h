/*
    City Production Queue

    The last product of a queue is what the city does when everything above it is done: Trade Goods, Housing or Repeat.
    A human city's 'construction' is always the first product of its queue.
*/

#ifndef CITYQUEUE_H
#define CITYQUEUE_H

#include "MOM_DAT.h"
#include "MOX_TYPE.h"



#ifdef __cplusplus
extern "C" {
#endif



void City_Queue_Next(int16_t city_idx);
void City_Queue_Skip(int16_t city_idx);



#ifdef __cplusplus
}
#endif



#endif /* CITYQUEUE_H */
