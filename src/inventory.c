#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "inventory.h"
#include <pthread.h>
#include <stdbool.h>
#include <limits.h>

//Idea: use the second writers-readers problem solution
// For now, I have only "copied" the solution we saw in class
// But there is a problem -> BUSY waiting! 
// We need now to modify the logic of the lock to fix it
// I think we might need a condition variable

// Mutexes, semaphores and condition variables:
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



int loadInventory(const char *filename) {
    FILE *file = fopen(filename, "r");

    if (file == NULL) {
        perror("Error opening inventory file");
        return -1;
    }

    char line[256];
    Item item;
    Item *items = NULL;
    int count = 0;

    // Skip the CSV header
    if (fgets(line, sizeof(line), file) == NULL) {
        fprintf(stderr, "Cannot read CSV header\n");
        fclose(file);
        return -1;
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
            return -1;
        }

        // Allocate memory for one more item
        Item *temp = realloc(items, (count + 1) * sizeof(Item));

        if (temp == NULL) {
            perror("Memory allocation failed");
            free(items);
            fclose(file);
            return -1;
        }

        items = temp;
        items[count] = item;
        count++;
    }

    if (ferror(file)) {
        perror("Error reading inventory file");
        free(items);
        fclose(file);
        return -1;
    }

    fclose(file);

    free(inventory);
    inventory = items;
    itemCount = count;

    return itemCount;
}

//Reader

bool validateOrder(Order* order) {
    readLock();

    bool valid = false;

    if (order != NULL && order->quantity > 0) {
        Item item = getItem(order->item_id);

        if (item.item_id != -1 && item.stock_level > 0) {
            valid = true;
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
int decrementInventory(Order order) {
    writeLock();

    int index = findItemIndex(order.item_id);
    int fulfilled = -1;

    // Modify inventory
    if (index != -1 && order.quantity > 0) {

        if (inventory[index].stock_level >= order.quantity) {
            fulfilled = order.quantity;
        } else {
            fulfilled = inventory[index].stock_level;
        }

        inventory[index].stock_level -= fulfilled;
    }

    writeUnlock();

    return fulfilled;
}

// Writer
int incrementInventory(RestockShipment restockShipment) {
    writeLock();

    int index = findItemIndex(restockShipment.item_id);
    int result = -1;

    // Modify inventory
    if (index != -1 && restockShipment.quantity > 0) {

        if (restockShipment.quantity <=
            INT_MAX - inventory[index].stock_level) {

            inventory[index].stock_level +=
                restockShipment.quantity;

            result = 0;
        }
    }

    writeUnlock();

    return result;
}


//Helper function. Remember that it must be used inside the modify inventory or access inventory part

Item getItem(int id) {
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
void freeInventory(void) {
    free(inventory);
    inventory = NULL;
    itemCount = 0;
}

