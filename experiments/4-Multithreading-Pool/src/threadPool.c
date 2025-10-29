#include "../include/threadPool.h"
#include "../include/handleRequest.h"

void* workTask(void* arg) {
    while (1) {
        ThreadTask t = dequeueTask();

        if (higherPriorityExists(t.priority) && t.resumable) {
            enqueueTask(t);
            continue;
        }

        t.execute(t.data); 
    }
}

void start_worker_pool() {
    long num_cores = sysconf(_SC_NPROCESSORS_ONLN);
    if (num_cores < 1) num_cores = 1; // Fallback

    pthread_t* workers = malloc(sizeof(pthread_t) * num_cores);
    for (long i = 0; i < num_cores; i++) {
        pthread_create(&workers[i], NULL, workTask, NULL);
    }

    printf("Spawned %ld worker threads\n", num_cores);
}