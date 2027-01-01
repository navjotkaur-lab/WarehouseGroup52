#include "queue.h"
#include "utils.h"
#include <errno.h>
#include <string.h>

int init_queue (OrderQueue * q, int capacity){
	int result = pthread_mutex_init(&q->mutex, NULL);
    if (result!=0){
		fprintf(stderr, "pthread_mutex_init failed: %s\n", strerror(result));
		return INIT_ERROR;
	}
	if (sem_init(&q->full, 0, capacity)==-1){
		perror("sem_init full failed");
    	pthread_mutex_destroy(&q->mutex);
		return INIT_ERROR;
	}
	if (sem_init(&q->empty, 0, 0)){
		perror("sem_init empty failed");
    	sem_destroy(&q->full);
    	pthread_mutex_destroy(&q->mutex);
		return INIT_ERROR;
	}
    q->insertPointer = 0;
    q->removePointer = 0;
	q-> max_queue_capacity =capacity;
	q->queue= calloc(capacity, sizeof(Order *));

	if (q->queue == NULL){
		perror("calloc queue failed");
    	sem_destroy(&q->empty);
    	sem_destroy(&q->full);
    	pthread_mutex_destroy(&q->mutex);
		return MEMORY_ERROR;
	}

	return 0;
}

int insert_to_queue(Order * item, OrderQueue * q){
	while (sem_wait(&q->full)==-1){
		if (errno == EINTR){
			continue;
		}
		perror("sem_wait full failed");
		return SEMAPHORE_ERROR;
	}

	int result = pthread_mutex_lock(&q->mutex);
	if (result!= 0){
		fprintf(stderr, "pthread_mutex_lock failed: %s\n", strerror(result));
		if (sem_post(&q->full) == -1) {
        	perror("sem_post full failed");
    	}
		return MUTEX_ERROR;
	}	

	q->queue[q->insertPointer] = item;
	q->insertPointer = (q->insertPointer + 1) % q->max_queue_capacity;

	result = pthread_mutex_unlock(&q->mutex);
	if (result!=0){
		fprintf(stderr, "pthread_mutex_unlock failed: %s\n", strerror(result));
		return MUTEX_ERROR;
	}
	if (sem_post(&q->empty)==-1){
		perror("sem_post empty failed");
		return SEMAPHORE_ERROR;
	}

	return 0;
}

int remove_from_queue(Order ** item, OrderQueue * q){
	while (sem_wait(&q->empty)==-1){
		if (errno == EINTR){
			continue;
		}
		perror("sem_wait empty failed");
		return SEMAPHORE_ERROR;
	}

    int result = pthread_mutex_lock(&q->mutex);
	if (result!= 0){
		fprintf(stderr, "pthread_mutex_lock failed: %s\n", strerror(result));
		if (sem_post(&q->empty) == -1) {
        	perror("sem_post empty failed");
    	}
		return MUTEX_ERROR;
	}	

	*item = q->queue[q->removePointer];
	q->queue[q->removePointer] = NULL;
	q->removePointer = (q->removePointer + 1) % q->max_queue_capacity;

	result = pthread_mutex_unlock(&q->mutex);
	if (result!=0){
		fprintf(stderr, "pthread_mutex_unlock failed: %s\n", strerror(result));
		return MUTEX_ERROR;
	}
	if (sem_post(&q->full)==-1){
		perror("sem_post full failed");
		return SEMAPHORE_ERROR;
	}
	return 0;
}

int destroy_queue (OrderQueue * q){
	int exit_code = 0;

	int result = pthread_mutex_destroy(&q->mutex);
	if (result!=0){
		fprintf(stderr, "pthread_mutex_destroy failed: %s\n", strerror(result));
		exit_code = MUTEX_ERROR;
	}
	if (sem_destroy(&q->empty)==-1){
		perror("sem_destroy empty failed");
		exit_code = SEMAPHORE_ERROR;
	}
	if (sem_destroy(&q->full)==-1){
		perror("sem_destroy full failed");
		exit_code = SEMAPHORE_ERROR;
	}

	for (int i = 0; i<q->max_queue_capacity; i++){
		free(q->queue[i]);
		q->queue[i]=NULL;
		//todo() -> Maybe add the unfinished order to the log?, but this shouldn't happen according to the impl
	}

	free(q->queue);
	q->queue = NULL;

	q->max_queue_capacity= 0;
    q->insertPointer= 0;
    q->removePointer= 0;

	return exit_code;
}