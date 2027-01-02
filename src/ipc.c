#include "ipc.h"
#include "utils.h"
#include <stdio.h>
#include <errno.h>

int init_msg_queue(){
    struct mq_attr attr;
    attr.mq_flags = 0;           
    attr.mq_maxmsg = 10; // Should we keep this number?     
    attr.mq_msgsize = sizeof(RestockShipment);
    attr.mq_curmsgs = 0;

    mqd_t mq = mq_open(RESTOCK_QUEUE_NAME, O_CREAT | O_EXCL | O_RDWR, 0660, &attr);
    if (mq == (mqd_t) -1) {
        //todo!()-> handle errors correctly
        perror("mq_open failed");
        return IPC_ERROR;
    }

    if (mq_close(mq) == -1) {
        perror("mq_close failed");
        return IPC_ERROR;
    }

    return 0;
}
int send_restock (mqd_t msg_queue, RestockShipment restock){
    
    if (mq_send(msg_queue, (const char *)&restock, sizeof(RestockShipment), 0) == -1){
        if (errno == EAGAIN){
            return QUEUE_FULL;
        }
        perror("mq_send failed");
        return IPC_ERROR;
    }
    
    return 0;
}

int receive_restock(mqd_t msg_queue, RestockShipment * restock){

    do{
        if (mq_receive(msg_queue, (char *)restock, sizeof(RestockShipment), NULL)==-1){
            if (errno == EINTR){
                continue;
            }
            perror("mq_receive failed");
            return IPC_ERROR;
        }
        else{
            break;
        }
    }while(true);

    return 0;
}

int unlink_msg_queue() {
    if (mq_unlink(RESTOCK_QUEUE_NAME) == -1) {
        perror("mq_unlink failed");
        return IPC_ERROR;
    }

    return 0;
}