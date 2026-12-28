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
        current_order = malloc(sizeof(Order));

        // Validating order
        if (!validateOrder(current_order)){
            // todo() -> handle error
            perror("Order not validated");
            free(current_order);
            continue;
        }

        // PUTTING ORDER into pending order queue (producer)
        if (insert_to_queue(current_order, &pending_orders_queue)!= 0){
            // todo() -> error handling
            perror("Inserting to pending_orders_queue");
            free(current_order);
            continue;
        }
        
    }

}

// Picker robots (consumers/producers)
void *picker(void *param){
    Order * current_order;
    
    while (true){
        //GETTING ORDER from pending orders queue (consumer)
        if (remove_from_queue(&current_order, &pending_orders_queue)!= 0){
            // todo() -> error handling
            perror("Removing from pending_orders_queue");
            continue;
        }

        current_order->stage = PICKING;

        decrementInventory(current_order); // todo() -> Should I handle errors here? 

        sleep((rand() % 3) + 1); //random duration from 1 to 3

        // PUTTING ORDER into packing queue (producer)
        if (insert_to_queue(current_order, &packing_queue)!= 0){
            // todo() -> error handling
            perror("Inserting to packing_queue");
            free(current_order);
        }
    }
}

// Packers (consumers)
void *packer(void *param){
     Order * current_order;
    
    while (true){
        //GETTING ORDER from pending orders queue (consumer)
        if (remove_from_queue(&current_order, &packing_queue)!= 0){
            // todo() -> error handling
            perror("Removing from packing queue");
            continue;
        }

        current_order->stage = PACKING;

        sleep((rand() % 3) + 1); //random duration from 1 to 3

        current_order->stage = SHIPPED;

        //todo() -> add it to orders.log

        free(current_order);
    }
}

// This thread is responsible for getting restock requests from the IPC that comes from the suppliers
void *restock_inventory (void *param){
    // Blocking mode, so no busy waiting
    mqd_t mq = mq_open(RESTOCK_QUEUE_NAME, O_RDONLY);

    if (mq == (mqd_t)-1) {
        //todo() -> handle errors
        perror("mq_open");
        return NULL; 
    }

    while (true){
        RestockShipment restock;
        if (receive_restock(mq, &restock)==-1){
            perror("mq_receive"); //Should this actually be an error?
            continue;
        }

        incrementInventory(restock); // todo() -> Should the errors be handled here or in the inventory?
    }

    if (mq_close(mq) == -1) {
        perror("mq_close");
        return NULL;
    }
}

int main(int argc, char *argv[]){
    // First argv is receiver thread pool size
    // Second argv is picker thread pool size
    // Third argv is packers thread pool size
    // Fourth argv is the max queue capacity
    // Fifth argv is the inventory file

    if (argc != 4){

        // todo()-> handle errors as specified in the doc
        perror("Wrong number of arguments");

        return -1;
    }

    int receiverThreads = atoi(argv[1]);
    int pickerThreads = atoi(argv[2]);
    int packerThreads = atoi(argv[3]);
    int queueCapacity = atoi(argv[4])
    char* filename = argv[5];

    // Uncomment for "full ramdomness"
    //srand(time(0));
    loadInventory(filename); // todo() ->  error handling
    init_queue(&pending_orders_queue, queueCapacity); //todo()-> error handling
    init_queue(&packing_queue, queueCapacity); // todo() -> error handling

    //Create threads
    pthread_t pid_receiver[receiverThreads];
    pthread_t pid_picker[pickerThreads];
    pthread_t pid_packer[packerThreads];

	for(int i = 0; i < receiverThreads; i++){
		pthread_create(&pid_receiver[i],NULL,&receiver,NULL);
	}

	for(int j = 0; j < pickerThreads; j++){
		pthread_create(&pid_picker[i],NULL,&picker,NULL);
	}

    for(int k = 0; k < packerThreads; k++){
		pthread_create(&pid_packer[i],NULL,&packer,NULL);
	}

    //Restocking thread (only one)
    pthread_t pid_restoking;

    pthread_create(&pid_restoking,NULL,&restock_inventory,NULL);

    // Join for threads

    for(int i = 0; i < receiverThreads; i++){
		pthread_join(pid_receiver[i],NULL);
	}

	for(int j = 0; j < pickerThreads; j++){
		pthread_join(pid_picker[i],NULL);
	}

    for(int k = 0; k < packerThreads; k++){
		pthread_join(pid_packer[i],NULL);
	}

    pthread_join(pid_restoking, NULL);

    return 0;
}