#ifndef INVENTORY_H
#define INVENTORY_H

#include <stdbool.h>

#define MAX_DESC 64
#define MAX_CATEG 16
#define CLIENT_ID_MAX 32
#define STOP_RESTOCK -1

// Item struct
typedef struct{
    int item_id;
    char description[MAX_DESC];
    char category[MAX_CATEG];
    int stock_level;

} Item;

// Stage of the order enum
enum Stage{
    RECEIVED,
    PICKING,
    PACKING,
    SHIPPED
};

// Order struct
typedef struct{
    char client_id[CLIENT_ID_MAX];
    int item_id;
    int quantity;
    enum Stage stage;  
} Order;

//Restocking shipment struct
typedef struct{
    int supplier_id;
    int item_id;
    int quantity;
} RestockShipment;
// a restock with id -1 means stop restocking

int loadInventory(const char *filename);

int validateOrder(Order* order);

int decrementInventory(Order * order, int* fulfilled);

int incrementInventory(RestockShipment restockShipment);

void freeInventory(void);

#endif