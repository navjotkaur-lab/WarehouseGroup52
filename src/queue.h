#ifndef QUEUE_H
#define QUEUE_H

#include "inventory.h"
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <sys/types.h>

typedef struct {
    Order** queue;
    
    pthread_mutex_t mutex;
    sem_t empty;
    sem_t full;

    int insertPointer;
    int removePointer;

    int max_queue_capacity;

} OrderQueue;

int init_queue (OrderQueue * q, int capacity);

int insert_to_queue(Order * item, OrderQueue * q);

int remove_from_queue(Order ** item, OrderQueue * q);

int destroy_queue (OrderQueue * q);


#endif