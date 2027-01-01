#include <stdlib.h>
#include "inventory.h"
#include "queue.h"
#include <pthread.h>
#include "ipc.h"
#include <stdbool.h>
#include <signal.h>
#include <stdatomic.h>
#include "utils.h"
#include <errno.h>
#include <string.h>

#define QUEUE_SIZE 10

OrderQueue pending_orders_queue;
OrderQueue packing_queue;

static atomic_bool running = true;

//Threads

//NOTE: Maybe move these functions to another file??? (think about organizing files later)

//NOTE: Remember to update Stage of the order

//Order receivers (producers)
void *receiver(void *param){
    
    Order * current_order;
    
    while (atomic_load(&running)){
        // todo() -> gets an incoming orders from order.sh
        current_order = malloc(sizeof(Order));
        if (current_order == NULL){
            continue;
        }
        current_order->stage= RECEIVED;

        // Validating order
        if (validateOrder(current_order)!=0){
            // todo() -> handle error
            free(current_order);
            continue;
        }

        // PUTTING ORDER into pending order queue (producer)
        if (insert_to_queue(current_order, &pending_orders_queue)!= 0){
            // todo() -> error handling
            free(current_order);
            continue;
        }
        
    }

    return NULL;
}

// Picker robots (consumers/producers)
void *picker(void *param){
    Order * current_order;
    
    while (true){
        //GETTING ORDER from pending orders queue (consumer)
        if (remove_from_queue(&current_order, &pending_orders_queue)!= 0){
            continue;
        }

        // This is what tells the threads to stop
        if (current_order == NULL){
            break;
        }

        current_order->stage = PICKING;
        int fulfilled = 0; // use it for order logging

        if (decrementInventory(current_order, &fulfilled) != 0){
            //todo()-> error longging
            free(current_order);
            continue;
        }

        sleep((rand() % 3) + 1); //random duration from 1 to 3

        // PUTTING ORDER into packing queue (producer)
        if (insert_to_queue(current_order, &packing_queue)!= 0){
            free(current_order);
        }
    }

    return NULL;
}

// Packers (consumers)
void *packer(void *param){
     Order * current_order;
    
    while (true){
        //GETTING ORDER from pending orders queue (consumer)
        if (remove_from_queue(&current_order, &packing_queue)!= 0){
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

    return NULL;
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
    while (true){
        RestockShipment restock;
        if (receive_restock(mq, &restock)!=0){
            if (errno == EINTR){
                continue;
            }
            break;
        }

        if (restock.item_id == STOP_RESTOCK){
            break;
        }

        incrementInventory(restock); // todo() -> Should the errors be handled here or in the inventory?
    }

    if (mq_close(mq) == -1) {
        perror("mq_close failed");
    }

    return NULL;
}

static int cleanup(){
    int out = destroy_queue(&pending_orders_queue);
    if (out != 0){
        return out;
    }
    out = destroy_queue(&packing_queue);
    if (out != 0){
        return out;
    }
    freeInventory();
    return 0;
}

int main(int argc, char *argv[]){
    // First argv is receiver thread pool size
    // Second argv is picker thread pool size
    // Third argv is packers thread pool size
    // Fourth argv is the max queue capacity
    // Fifth argv is the inventory file

    int exit_code = 0;

    if (argc != 6){
        fprintf(stderr, "Wrong number of arguments");
        return INVALID_PARAMETER;
    }

    // atoi() returns 0 when there is an error (good because 0 in anyway an invalid input)

    int receiverThreads = atoi(argv[1]);
    if (receiverThreads <= 0){
        fprintf(stderr, "Invalid number of threads");
        return INVALID_PARAMETER;
    }

    int pickerThreads = atoi(argv[2]);
    if (pickerThreads <= 0){
        fprintf(stderr, "Invalid number of threads");
        return INVALID_PARAMETER;
    }

    int packerThreads = atoi(argv[3]);
    if (packerThreads <= 0){
        fprintf(stderr, "Invalid number of threads");
        return INVALID_PARAMETER;
    }

    int queueCapacity = atoi(argv[4]);
    if (queueCapacity <= 0){
        fprintf(stderr, "Invalid queue capacity");
        return INVALID_PARAMETER;
    }

    char* filename = argv[5];

    // Uncomment for "full ramdomness"
    //srand(time(0));

    if (loadInventory(filename)!=0){
        return FILE_ERROR;
    }
    int queue_out = init_queue(&pending_orders_queue, queueCapacity);
    if (queue_out!=0){
        freeInventory();
        return queue_out;
    }
    queue_out =  init_queue(&packing_queue, queueCapacity);
    if (queue_out!=0){
        freeInventory();
        destroy_queue(&pending_orders_queue);
        return queue_out;
    }

    //Signal Mask (a SIGTERM should not iterupt the threads we are abou to create)
    sigset_t set;
    if (sigemptyset(&set)==-1){
        perror("sigemptyset failed");
        cleanup();
        return INIT_ERROR;
    }
    if (sigaddset(&set, SIGTERM)==-1){
        perror("sigaddset failed");
        cleanup();
        return INIT_ERROR;
    }
    int sigmask = pthread_sigmask(SIG_BLOCK, &set, NULL);
    if (sigmask != 0){
        fprintf(stderr, "pthread_sigmask failed: %s\n", strerror(sigmask));
        cleanup();
        return THREAD_ERROR;
    }

    //Create threads
    pthread_t pid_receiver[receiverThreads];
    pthread_t pid_picker[pickerThreads];
    pthread_t pid_packer[packerThreads];

	for(int j = 0; j < pickerThreads; j++){
		int result = pthread_create(&pid_picker[j],NULL,&picker,NULL);
        if (result != 0) {
            fprintf(stderr, "pthread_create failed: %s\n", strerror(result));
            exit(THREAD_ERROR);
        }
	}

    for(int k = 0; k < packerThreads; k++){
		int result = pthread_create(&pid_packer[k],NULL,&packer,NULL);
        if (result != 0) {
            fprintf(stderr, "pthread_create failed: %s\n", strerror(result));
            exit(THREAD_ERROR);
        }
	}

    for(int i = 0; i < receiverThreads; i++){
		int result = pthread_create(&pid_receiver[i],NULL,&receiver,NULL);
        if (result != 0) {
            fprintf(stderr, "pthread_create failed: %s\n", strerror(result));
            exit(THREAD_ERROR);
        }
	}

    //Restocking thread (only one)
    pthread_t pid_restoking;

    int result = pthread_create(&pid_restoking,NULL,&restock_inventory,NULL);
    if (result != 0) {
            fprintf(stderr, "pthread_create failed: %s\n", strerror(result));
            exit(THREAD_ERROR);
        }

    //Wait for SIGTERM
    int sig = 0;
    if (sigwait(&set,&sig) != 0 || sig != SIGTERM){
        fprintf(stderr, "sigwait failed:\n");
        exit(THREAD_ERROR);
    }

    // Start shutdown
    atomic_store(&running, false);

    mqd_t mq = mq_open(RESTOCK_QUEUE_NAME, O_WRONLY);
    bool stop_sent = false;

    if (mq == (mqd_t)-1) {
        perror("mq_open failed");
        exit_code = IPC_ERROR; 
    }
    else{
        if (send_restock(mq, (RestockShipment){-1, -1, -1})!= 0){
            exit_code = IPC_ERROR;
        }
        else{
            stop_sent = true;
        }

        if (mq_close(mq) == -1) {
            perror("mq_close failed");
            exit_code = IPC_ERROR;
        }
    }
    
    // Join the threads

    for(int i = 0; i < receiverThreads; i++){
		int result = pthread_join(pid_receiver[i],NULL);
        if (result != 0) {
            fprintf(stderr, "pthread_join failed: %s\n", strerror(result));
            exit_code = THREAD_ERROR;
        }
	}

    // This will tell the pickers to stop once the queue is empty
    for(int j = 0; j < pickerThreads; j++){
		int result = insert_to_queue(NULL, &pending_orders_queue);
        if (result != 0) {
            fprintf(stderr, "insert_to_queue failed\n");
            exit_code = result;
        }
	}

	for(int j = 0; j < pickerThreads; j++){
		int result = pthread_join(pid_picker[j],NULL);
        if (result != 0) {
            fprintf(stderr, "pthread_join failed: %s\n", strerror(result));
            exit_code = THREAD_ERROR;
        }
	}

    // This will tell the packers to stop once the queue is empty
    for(int k = 0; k < packerThreads; k++){
		int result = insert_to_queue(NULL, &packing_queue);
        if (result != 0) {
            fprintf(stderr, "insert_to_queue failed \n");
            exit_code = result;
        }
	}

    for(int k = 0; k < packerThreads; k++){
		int result = pthread_join(pid_packer[k],NULL);
        if (result != 0) {
            fprintf(stderr, "pthread_join failed: %s\n", strerror(result));
            exit_code = THREAD_ERROR;
        }
	}

    // If stop was not set, the join for the restock would get stuck forever
    if (stop_sent){
        result =pthread_join(pid_restoking, NULL);
        if (result != 0) {
            fprintf(stderr, "pthread_join failed: %s\n", strerror(result));
            exit_code = THREAD_ERROR;
        }
    }

    int clean = cleanup();
    if (clean!= 0){
        return clean;
    }

    return exit_code;
}