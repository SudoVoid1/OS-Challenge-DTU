#include "../include/priorityQueue.h"
#include "../include/handleRequest.h" 
#include <pthread.h>
#include <stdio.h>
#include "../include/worker.h"
pthread_mutex_t completed_mutex = PTHREAD_MUTEX_INITIALIZER;
QueuedRequest* completed_requests[MAX_COMPLETED];
int completed_count = 0;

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
            pthread_mutex_lock(&completed_mutex);
            process_request(qr);
            if (completed_count < MAX_COMPLETED) {
                completed_requests[completed_count++] = qr;
                printf("Pushed completed request for client_fd %d\n", qr->client_fd);
            } else {
                printf("To Many Completed Requests\n");
            }
            pthread_mutex_unlock(&completed_mutex); 
            clock_gettime(CLOCK_MONOTONIC, &end);
            printf("Time taken: %ld ns\n", (end.tv_sec - start.tv_sec) * 1000000000 + (end.tv_nsec - start.tv_nsec));
        } else {
            printf("Worker got NULL request\n");
        }
    }
    return NULL;
}