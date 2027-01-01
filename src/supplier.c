#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include "inventory.h"
#include "ipc.h"
#include "utils.h"

typedef struct{;
    int item_id;
    int quantity_per_shipment;
    int interval;  
} RestockConfig;

int read_config_file(const char * filename, RestockConfig * array, int* array_size){
    int fd = open(filename, O_RDONLY);

    if (fd == -1){
        char message[256];
        snprintf(message, sizeof(message), "Failed to open file '%s'", filename);
        perror(message);
        return FILE_ERROR;
    }

    //todo() -> Read config

    //todo() -> return an array

    if (close(fd) == -1) {
        perror("close file failed");
        return FILE_ERROR;
    }

    return 0;
}

int main(int argc, char *argv[]){
    // First argv is the id of the supplier
    // Second argv is the config file
    
    if (argc != 3){
        fprintf(stderr, "Wrong number of arguments");
        return INVALID_PARAMETER;
    }
    
    int supplier_id = atoi(argv[1]);
    if (supplier_id <0){
        fprintf(stderr, "Invalid supplier id");
        return INVALID_PARAMETER;
    }
    char* filename = argv[2];

    //Read supplier_id.conf file
    RestockConfig configuration[];
    int config_size;
    if (read_config_file(filename, &configuration, &config_size)!=0){
        return FILE_ERROR;
    }

    // Non blocking, if message queue is full, skip restocking
    mqd_t mq = mq_open(RESTOCK_QUEUE_NAME, O_WRONLY | O_NONBLOCK);

    if (mq == (mqd_t)-1) {
        perror("mq_open failed");
        return IPC_ERROR;
    }


    //todo() -> Restocking

    if (mq_close(mq) == -1) {
        perror("mq_close failed");
        return IPC_ERROR;
    }

    return 0;
}