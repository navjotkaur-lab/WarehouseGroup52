#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "inventory.h"
#include <pthread.h>
#include <semaphore.h>
#include <stdbool.h>

//Idea: use the second writers-readers problem solution
// For now, I have only "copied" the solution we saw in class
// But there is a problem -> BUSY waiting! 
// We need now to modify the logic of the lock to fix it
// I think we might need a condition variable

// Mutexes, semaphores and condition variables:
sem_t wrt;
pthread_mutex_t mutex;
pthread_mutex_t writers_inwait_mutex;

//Remember to initialize them

int numreader = 0;
int waiting_writers = 0;

//Reader
bool validateOrder(Order* order){
    //Remove busy waiting
    while (1) {
        pthread_mutex_lock(&writers_inwait_mutex);
        int writers_waiting = waiting_writers;
        pthread_mutex_unlock(&writers_inwait_mutex);
        if (writers_waiting == 0) break;
        usleep(100); 
    }

    pthread_mutex_lock(&mutex);
    numreader++;
    if(numreader == 1) {
        sem_wait(&wrt);
    }
    pthread_mutex_unlock(&mutex);

    //Acess inventory

    pthread_mutex_lock(&mutex);
    numreader--;
    if(numreader == 0) {
        sem_post(&wrt);
    }
    pthread_mutex_unlock(&mutex);

    //Temporary
    return true
}

//Writer
void decrementInventory (Order order){
    pthread_mutex_lock(&writers_inwait_mutex);
    waiting_writers++;
    pthread_mutex_unlock(&writers_inwait_mutex);

    sem_wait(&wrt);

    pthread_mutex_lock(&writers_inwait_mutex);
    waiting_writers--;
    pthread_mutex_unlock(&writers_inwait_mutex);

    //Modify inventory

    sem_post(&wrt);
}

//Writer
void incrementInventory (RestockShipment restockShipment){
    pthread_mutex_lock(&writers_inwait_mutex);
    waiting_writers++;
    pthread_mutex_unlock(&writers_inwait_mutex);

    sem_wait(&wrt);

    pthread_mutex_lock(&writers_inwait_mutex);
    waiting_writers--;
    pthread_mutex_unlock(&writers_inwait_mutex);

    //Modify inventory

    sem_post(&wrt);
}

//Helper function. Remember that it must be used inside the modify inventory or access inventory part
Item getItem(int id){
    //todo
}