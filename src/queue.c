#include "queue.h"

int init_queue (OrderQueue * q, int capacity){
    pthread_mutex_init(&q->mutex, NULL);
	sem_init(&q->full, 0, capacity);
	sem_init(&q->empty, 0, 0);
    q->insertPointer = 0;
    q->removePointer = 0;
	q-> max_queue_capacity =capacity;
	q->queue= malloc(capacity * sizeof(Order *));

	return 0;
}

int insert_to_queue(Order * item, OrderQueue * q){
	sem_wait(&q->full);
	pthread_mutex_lock(&q->mutex);	

	q->queue[q->insertPointer] = item;
	q->insertPointer = (q->insertPointer + 1) % q->max_queue_capacity;

	pthread_mutex_unlock(&q->mutex);
	sem_post(&q->empty);

	return 0;
}

int remove_from_queue(Order ** item, OrderQueue * q){
	sem_wait(&q->empty);
    pthread_mutex_lock(&q->mutex);

	*item = q->queue[q->removePointer];
	q->queue[q->removePointer] = NULL;
	q->removePointer = (q->removePointer + 1) % q->max_queue_capacity;

	pthread_mutex_unlock(&q->mutex);
    sem_post(&q->full);
	return 0;
}

int destroy_queue (OrderQueue * q){
	pthread_mutex_destroy(&q->mutex);
	sem_destroy(&q->empty);
	sem_destroy(&q->full);

	for (int i = 0; i<q->max_queue_capacity; i++){
		free(q->queue[i]);
		q->queue[i]=NULL;
		//todo() -> Maybe add the unfinished order to the log?
	}

	free(q->queue);
	q->queue = NULL;

	q->max_queue_capacity= 0;
    q->insertPointer= 0;
    q->removePointer= 0;

	return 0;
}