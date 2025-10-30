#include "../include/threadPool.h"
#include "../include/handleRequest.h"
#include "../include/signals.h"

ThreadPool g_threadPool;
static pthread_cond_t taskReady = PTHREAD_COND_INITIALIZER;

void* workTask(void* arg) {
    while (!atomic_load(&shutdown_requested)) {
        ThreadTask t = dequeueTask();

        if (higherPriorityExists(t.priority) && t.resumable) {
            enqueueTask(t);
            continue;
        }

        t.execute(t.data); 
    }
    return NULL;
}

void createThreadPool() {
    long num_cores = sysconf(_SC_NPROCESSORS_ONLN);
    if (num_cores < 1) num_cores = 1; // Fallback

    g_threadPool.num_workers = num_cores-1;
    g_threadPool.workers = malloc(sizeof(pthread_t) * num_cores);

    for (long i = 0; i < num_cores-1; i++) {
        pthread_create(&g_threadPool.workers[i], NULL, workTask, NULL);
    }

    printf("Spawned %ld worker threads\n", num_cores-1);
}
void cleanUpThreads() {
    atomic_store(&shutdown_requested, 1);
    pthread_cond_signal(&taskReady);
    for (long i = 0; i < g_threadPool.num_workers; i++) {
        pthread_join(g_threadPool.workers[i], NULL);
        printf("Joining threads");
    }

    free(g_threadPool.workers);
}