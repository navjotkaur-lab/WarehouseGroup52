#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "inventory.h"
#include <pthread.h>
#include <stdbool.h>
#include <limits.h>
#include "utils.h"

//Idea: use the second writers-readers problem solution

// Mutex and condition variable:
static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t condition = PTHREAD_COND_INITIALIZER;

static int numreader = 0;
static int waiting_writers = 0;
static bool writer_active = false;


static Item *inventory = NULL;
static int itemCount = 0;

static void readLock(void) {
    pthread_mutex_lock(&mutex);

    while (writer_active || waiting_writers > 0) {
        pthread_cond_wait(&condition, &mutex);
    }

    numreader++;

    pthread_mutex_unlock(&mutex);
}

static void readUnlock(void) {
    pthread_mutex_lock(&mutex);

    numreader--;

    if (numreader == 0) {
        pthread_cond_broadcast(&condition);
    }

    pthread_mutex_unlock(&mutex);
}

static void writeLock(void) {
    pthread_mutex_lock(&mutex);

    waiting_writers++;

    while (writer_active || numreader > 0) {
        pthread_cond_wait(&condition, &mutex);
    }

    waiting_writers--;
    writer_active = true;

    pthread_mutex_unlock(&mutex);
}

static void writeUnlock(void) {
    pthread_mutex_lock(&mutex);

    writer_active = false;

    pthread_cond_broadcast(&condition);

    pthread_mutex_unlock(&mutex);
}

//Helper function. Remember that it must be used inside the modify inventory or access inventory part
static Item getItem(int id) {
    for (int i = 0; i < itemCount; i++) {
        if (inventory[i].item_id == id) {
            return inventory[i];
        }
    }

    // Return an invalid item if the ID is not found
    Item notFound = {0};
    notFound.item_id = -1;

    return notFound;
}

int loadInventory(const char *filename) {
    FILE *file = fopen(filename, "r");

    if (file == NULL) {
        perror("Error opening inventory file");
        return  FILE_ERROR;
    }

    char line[256];
    Item item;
    Item *items = NULL;
    int count = 0;

    // Skip the CSV header
    if (fgets(line, sizeof(line), file) == NULL) {
        fprintf(stderr, "Cannot read CSV header\n");
        fclose(file);
        return FILE_ERROR;
    }

    // Read each item from the CSV file
    while (fgets(line, sizeof(line), file) != NULL) {
        int result = sscanf(
            line,
            "%d,\"%63[^\"]\",\"%15[^\"]\",%d",
            &item.item_id,
            item.description,
            item.category,
            &item.stock_level
        );

        if (result != 4 || item.item_id <= 0 ||
            item.stock_level < 0) {
            fprintf(stderr, "Invalid CSV row: %s\n", line);
            free(items);
            fclose(file);
            return FILE_ERROR;
        }

        // Allocate memory for one more item
        Item *temp = realloc(items, (count + 1) * sizeof(Item));

        if (temp == NULL) {
            perror("Memory allocation failed");
            free(items);
            fclose(file);
            return MEMORY_ERROR;
        }

        items = temp;
        items[count] = item;
        count++;
    }

    if (ferror(file)) {
        perror("Error reading inventory file");
        free(items);
        fclose(file);
        return FILE_ERROR;
    }

    fclose(file);

    free(inventory);
    inventory = items;
    itemCount = count;

    return 0;
}

//Reader

int validateOrder(Order* order) {
    readLock();

    int valid = 0;

    if (order == NULL){
        valid = INVALID_PARAMETER;
    }
    else if (order->quantity <=0){
        valid = INVALID_QUANTITY;
    }
    else{
        Item item = getItem(order->item_id);

        if (item.item_id == -1){
            valid = ITEM_NOT_FOUND;
        }
        else if (item.stock_level <= 0){
            valid = OUT_OF_STOCK;
        }
    }

    readUnlock();

    return valid;
}

static int findItemIndex(int id) {
    for (int i = 0; i < itemCount; i++) {
        if (inventory[i].item_id == id) {
            return i;
        }
    }

    return -1;
}

// Writer
int decrementInventory(Order * order, int* fulfilled) {
    if (order == NULL){
        return INVALID_PARAMETER;
    }
    
    writeLock();

    int index = findItemIndex(order->item_id);
    int code = 0;
    *fulfilled = 0;

    // Modify inventory
    if (index == -1){
        code = ITEM_NOT_FOUND;
    }
    else if (order->quantity<=0){
        code = INVALID_QUANTITY;
    }
    else if (inventory[index].stock_level <= 0){
        code = OUT_OF_STOCK;
    }
    else {
        if (inventory[index].stock_level >= order->quantity) {
            *fulfilled = order->quantity;
        } else {
            *fulfilled = inventory[index].stock_level;
        }

        inventory[index].stock_level -= *fulfilled;
    }

    writeUnlock();

    return code;
}

// Writer
int incrementInventory(RestockShipment restockShipment) {
    writeLock();

    int index = findItemIndex(restockShipment.item_id);
    int code = -1;

    // Modify inventory
    if(index == -1){
        code = ITEM_NOT_FOUND;
    }
    else if (restockShipment.quantity<= 0){
        code = INVALID_QUANTITY;
    }
    else {
        if (restockShipment.quantity <= INT_MAX - inventory[index].stock_level) {

            inventory[index].stock_level += restockShipment.quantity;
            code = 0;
        }
        else{
            code = MEMORY_ERROR;
        }
    }

    writeUnlock();

    return code;
}

void freeInventory(void) {
    free(inventory);
    inventory = NULL;
    itemCount = 0;
}

