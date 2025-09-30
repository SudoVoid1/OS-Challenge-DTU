#include "../include/priorityQueue.h"
#include "../include/handleRequest.h" 
#include <pthread.h>
#include <stdio.h>

void* worker_loop(void* arg) {
    while (1) {
        printf("Worker thread awake\n");
        pthread_mutex_lock(&heap_mutex);
        while (heap_size == 0) {
            pthread_cond_wait(&heap_not_empty, &heap_mutex);
        }
        QueuedRequest* qr = extractMaxPriority();
        pthread_mutex_unlock(&heap_mutex);

        if (qr) {
            process_request(qr);
        }
    }
    return NULL;
}
