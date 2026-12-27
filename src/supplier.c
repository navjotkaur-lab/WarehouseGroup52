#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include "inventory.h"
#include "ipc.h"

// Supplier process
// Must communicate with warehouse process through a named FIFO or message queue)

int main(int argc, char *argv[]){
    // First argv is the number of the supplier
    
    if (argc != 2){

        // todo()-> handle errors as specified in the doc
        perror("Wrong number of arguments");

        return 1;
    }
    
    int supplier_id = atoi(argv[1]);

    //Read supplier_id.conf file
    read_config_file(supplier_id);

    mqd_t mq = mq_open(RESTOCK_QUEUE_NAME, O_WRONLY);

    if (mq == (mqd_t)-1) {
        //todo() -> handle errors
        perror("mq_open");
        return 1;
    }


    //Restocking

    if (mq_close(mq) == -1) {
        perror("mq_close");
        return -1;
    }

    return 0;
}

int read_config_file(int id){

    char path[256];
    snprintf(path, sizeof(path), "supplier_%d.conf", id);

    int fd = open(path, O_RDONLY);

    if (fd == -1){
        // todo() -> handle error
        perror(path);
        return 1;
    }


    //Read config

    close(fd);

    return 0;
}