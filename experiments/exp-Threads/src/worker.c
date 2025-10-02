#include "../include/priorityQueue.h"
#include "../include/handleRequest.h" 
#include <pthread.h>
#include <stdio.h>
#include "../include/worker.h"
pthread_mutex_t completed_mutex = PTHREAD_MUTEX_INITIALIZER;
QueuedRequest* completed_requests[MAX_COMPLETED];
int completed_count = 0;
atomic_int active_requests = 0;

void* worker_loop(void* arg) {
    printf("Worker thread started\n");
    while (1) {
        pthread_mutex_lock(&heap_mutex);
        while (heap_size == 0) {
            //printf("Worker sleeping\n");
            pthread_cond_wait(&heap_not_empty, &heap_mutex);
            //printf("Worker woke up\n");
        }

        QueuedRequest* qr = extractMaxPriority();
        pthread_mutex_unlock(&heap_mutex);

        if (qr) {
            printf("Worker processing request with priority %d\n", qr->req.priority);
            struct timespec start, end;
            clock_gettime(CLOCK_MONOTONIC, &start);
            atomic_fetch_add(&active_requests, 1);
            process_request(qr);
            atomic_fetch_sub(&active_requests, 1);
            clock_gettime(CLOCK_MONOTONIC, &end);
            printf("Time taken: %ld ns\n", (end.tv_sec - start.tv_sec) * 1000000000 + (end.tv_nsec - start.tv_nsec));
        } else {
            printf("Worker got NULL request\n");
        }
    }
    return NULL;
}
