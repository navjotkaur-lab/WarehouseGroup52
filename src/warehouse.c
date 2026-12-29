#include <stdlib.h>
#include "inventory.h"
#include "queue.h"
#include <pthread.h>
#include "ipc.h"
#include <stdbool.h>
#include <signal.h>
#include <stdatomic.h>

#define QUEUE_SIZE 10

OrderQueue pending_orders_queue;
OrderQueue packing_queue;

static volatile sig_atomic_t running = 1;

// Shutdown handler
void sigterm_handler (int signum){
    (void) signum;
    running = 0;
}

//Threads

//NOTE: Maybe move these functions to another file??? (think about organizing files later)

//NOTE: Remember to update Stage of the order

//Order receivers (producers)
void *receiver(void *param){
    
    Order * current_order;
    
    while (running == 1){
        // todo() -> gets an incoming orders from order.sh
        current_order = malloc(sizeof(Order));
        current_order->stage= RECEIVED;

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

        // This is what tells the threads to stop
        if (current_order == NULL){
            break;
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

        // This is what tells the threads to stop
        if (current_order == NULL){
            break;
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

    //todo() -> restock shutdown
    // Pickers decrement the inventory, so we continue the restock until they are done
    while (running == 1){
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

    struct sigaction act;
    act.sa_handler = sigterm_handler;
    sigemptyset(&act.sa_mask);
    act.sa_flags = 0;
    sigaction(SIGTERM, &act, NULL);

    if (argc != 6){
        // todo()-> handle errors as specified in the doc
        perror("Wrong number of arguments");
        return -1;
    }

    // atoi() returns 0 when there is an error (good because 0 in anyway an invalid input)

    int receiverThreads = atoi(argv[1]);
    if (receiver_threads <= 0){
        // todo()-> handle errors as specified in the doc
        perror("Invalid number of threads");
        return -1;
    }

    int pickerThreads = atoi(argv[2]);
    if (pickerThreads <= 0){
        // todo()-> handle errors as specified in the doc
        perror("Invalid number of threads");
        return -1;
    }

    int packerThreads = atoi(argv[3]);
    if (packerThreads <= 0){
        // todo()-> handle errors as specified in the doc
        perror("Invalid number of threads");
        return -1;
    }

    int queueCapacity = atoi(argv[4])
    if (queueCapacity <= 0){
        // todo()-> handle errors as specified in the doc
        perror("Invalid queue capacity");
        return -1;
    }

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

    receivers_active = receiverThreads;
    pickers_active = pickerThreads;

	for(int i = 0; i < receiverThreads; i++){
		pthread_create(&pid_receiver[i],NULL,&receiver,NULL);
	}

	for(int j = 0; j < pickerThreads; j++){
		pthread_create(&pid_picker[j],NULL,&picker,NULL);
	}

    for(int k = 0; k < packerThreads; k++){
		pthread_create(&pid_packer[k],NULL,&packer,NULL);
	}

    //Restocking thread (only one)
    pthread_t pid_restoking;

    pthread_create(&pid_restoking,NULL,&restock_inventory,NULL);

    // Join the threads

    for(int i = 0; i < receiverThreads; i++){
		pthread_join(pid_receiver[i],NULL);
	}

    // This will tell the pickers to stop once the queue is empty
    for(int j = 0; j < pickerThreads; j++){
		insert_to_queue(NULL, &pending_orders_queue);
	}

	for(int j = 0; j < pickerThreads; j++){
		pthread_join(pid_picker[j],NULL);
	}

    // This will tell the packers to stop once the queue is empty
    for(int k = 0; k < packerThreads; k++){
		insert_to_queue(NULL, &packing_queue);
	}

    for(int k = 0; k < packerThreads; k++){
		pthread_join(pid_packer[k],NULL);
	}

    pthread_join(pid_restoking, NULL);

    destroy_queue(&pending_orders_queue);
    destroy_queue(&packing_queue);
    freeInventory();

    return 0;
}