#ifndef IPC_H
#define IPC_H

#include <mqueue.h>
#include "inventory.h"

#define RESTOCK_QUEUE_NAME "/restock_queue"

int init_msg_queue();
int send_restock (mqd_t msg_queue, RestockShipment restock);
int receive_restock(mqd_t msg_queue, RestockShipment * restock);
int unlink_msg_queue();


#endif