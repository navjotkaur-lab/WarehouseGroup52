#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include "inventory.h"
#include "ipc.h"
#include "utils.h"
#include <signal.h>
#include <errno.h>

typedef struct{
    int item_id;
    int quantity_per_shipment;
    int interval;
    int next;  
} RestockConfig;

int read_config_file(const char * filename, RestockConfig ** array, int* array_size){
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
        fprintf(stderr, "Wrong number of arguments \n");
        return INVALID_PARAMETER;
    }
    
    int supplier_id = atoi(argv[1]);
    if (supplier_id <=0){
        fprintf(stderr, "Invalid supplier id \n");
        return INVALID_PARAMETER;
    }
    char* filename = argv[2];

    sigset_t set;
    if (sigemptyset(&set)==-1){
        perror("sigemptyset failed");
        return INIT_ERROR;
    }
    if (sigaddset(&set, SIGTERM)==-1){
        perror("sigaddset failed");
        return INIT_ERROR;
    }
    int sigmask = pthread_sigmask(SIG_BLOCK, &set, NULL);
    if (sigmask != 0){
        fprintf(stderr, "pthread_sigmask failed: %s\n", strerror(sigmask));
        return THREAD_ERROR;
    }

    //Read supplier_id.conf file
    RestockConfig * config = NULL;
    int config_size = 0;
    int out_config = read_config_file(filename, &config, &config_size);
    if (out_config != 0){
        return out_config;
    }

    int exit_code = 0;

    // Non blocking, if message queue is full, skip restocking
    mqd_t mq = mq_open(RESTOCK_QUEUE_NAME, O_WRONLY | O_NONBLOCK);

    if (mq == (mqd_t)-1) {
        perror("mq_open failed");
        free(config);
        return IPC_ERROR;
    }

    int now = 0;

    //Restocking
    while (exit_code == 0){
        int soonest = config[0].next;
        for (int i = 1; i<config_size; i++){
            if (config[i].next < soonest){
                soonest = config[i].next;
            }
        }

        struct timespec timeout = {0};
        int timeout_sec = soonest - now;
        if (timeout_sec > 0) {
            timeout.tv_sec = timeout_sec;
            timeout.tv_nsec = 0;
        }

        int out = sigtimedwait(&set, NULL, &timeout);

        if (out == SIGTERM){
            break;
        }
        else if (out == -1){
            if (errno == EINTR){
                continue;
            }
            else if (errno != EAGAIN){
                perror("sigtimedwait failed");
                exit_code = THREAD_ERROR;
                break;
            }
        }

        for (int i = 0; i<config_size; i++){
            if (config[i].next == soonest){
                RestockShipment restock = (RestockShipment){supplier_id, config[i].item_id, config[i].quantity_per_shipment};
                int result = send_restock (mq, restock);
                // Simply skip the restock if it's full
                if (result !=0 && result !=QUEUE_FULL){
                    exit_code = result;
                    break;
                }
                config[i].next += config[i].interval;
            }
        }

        now = soonest;
    }

    // Shutdown
    if (mq_close(mq) == -1) {
        perror("mq_close failed");
        exit_code = IPC_ERROR;
    }

    free(config);
    return exit_code;
}