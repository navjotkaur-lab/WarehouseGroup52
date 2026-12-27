#include <stdlib.h>
#include "inventory.h"
#include "queue.h"
#include <pthread.h>
#include "ipc.h"

#define QUEUE_SIZE 10

OrderQueue pending_orders_queue;
OrderQueue packing_queue;

//Threads

//NOTE: Maybe move these functions to another file??? (think about organizing files later)

//NOTE: Remember to update Stage of the order

//Order receivers (producers)
void *receiver(void *param){
    
    Order * current_order;
    
    while (true){
        // todo() -> gets an incoming orders from order.sh

        //todo() -> Validate order

        // PUTTING ORDER into pending order queue (producer)

        sem_wait(&pending_orders_queue.full);
		pthread_mutex_lock(&pending_orders_queue.mutex);

        insert_to_queue(current_order, &pending_orders_queue);

        pthread_mutex_unlock(&pending_orders_queue.mutex);
		sem_post(&pending_orders_queue.empty);
        
    }

}

// Picker robots (consumers/producers)
void *picker(void *param){
    Order * current_order;
    
    while (true){
        //GETTING ORDER from pending orders queue (consumer)
        sem_wait(&pending_orders_queue.empty);
        pthread_mutex_lock(&pending_orders_queue.mutex);

        // current order now stores the order that is going to the packing queue
        remove_from_queue(&current_order, &pending_orders_queue);

        pthread_mutex_unlock(&pending_orders_queue.mutex);
        sem_post(&pending_orders_queue.full);


        // todo()-> decrement_inventory

         // Should sleep be inside or outside the mutex???
         // Outside
        sleep((rand() % 3) + 1); //random duration from 1 to 3


        // PUTTING ORDER into packing queue (producer)
        sem_wait(&packing_queue.full);
		pthread_mutex_lock(&packing_queue.mutex);

        insert_to_queue(current_order, &packing_queue);

        pthread_mutex_unlock(&packing_queue.mutex);
		sem_post(&packing_queue.empty);
    }
}

// Packers (consumers)
void *packer(void *param){
     Order * current_order;
    
    while (true){
        //GETTING ORDER from pending orders queue (consumer)
        sem_wait(&packing_queue.empty);
        pthread_mutex_lock(&packing_queue.mutex);

        // current order now stores the order that is going to the packing queue
        remove_from_queue(&current_order, &packing_queue);

        pthread_mutex_unlock(&packing_queue.mutex);
        sem_post(&packing_queue.full);


        // Should sleep be inside or outside the mutex???
        sleep((rand() % 3) + 1); //random duration from 1 to 3
    }
}

// This thread is responsible for getting restock requests from the IPC that comes from the suppliers
void *restock_inventory (void *param){
    mqd_t mq = mq_open(RESTOCK_QUEUE_NAME, O_RDONLY);

    if (mq == (mqd_t)-1) {
        //todo() -> handle errors
        perror("mq_open");
    }

    while (true){
        RestockShipment restock;
        if (receive_restock(mq, &shipment)==-1){
            perror("mq_receive"); //Should this actually be an error?
            continue;
        }

        //todo() -> restock
    }

    if (mq_close(mq) == -1) {
        perror("mq_close");
        return -1;
    }
}

int main(int argc, char *argv[]){
    // First argv is receiver thread pool size
    // Second argv is picker thread pool size
    // Third argv is packers thread pool size

    if (argc != 4){

        // todo()-> handle errors as specified in the doc
        perror("Wrong number of arguments");

        return -1;
    }

    int receiverThreads = atoi(argv[1]);
    int pickerThreads = atoi(argv[2]);
    int packerThreads = atoi(argv[3]);

    // Uncomment for "full ramdomness"
    //srand(time(0));

    init_queue(&pending_orders_queue);
    init_queue(&packing_queue);

    //Create threads

    pthread_t pid;

	for(int i = 0; i < receiverThreads; i++){
		pthread_create(&pid,NULL,&receiver,NULL);
	}

	for(int j = 0; j < pickerThreads; j++){
		pthread_create(&pid,NULL,&picker,NULL);
	}

    for(int k = 0; k < packerThreads; k++){
		pthread_create(&pid,NULL,&packer,NULL);
	}

    //Restocking thread (only one)
    pthread_create(&pid,NULL,&restock_inventory,NULL);

    // Wait/Join for threads?

    return 0;
}