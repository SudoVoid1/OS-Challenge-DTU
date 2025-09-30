#include "../include/priorityQueue.h"
#include "../include/handleRequest.h" // for process_request()
#include <pthread.h>

void* worker_loop(void* arg) {
    while (1) {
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
