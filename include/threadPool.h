#ifndef THREADPOOL_H
#define THREADPOOL_H

#include "common.h"


#define NUM_CORES_DEFAULT = 1
extern volatile atomic_int shutdown_requested;
typedef struct {
    pthread_t* workers;
    long num_workers;
} ThreadPool;

void* work(void* a);
void createThreadPool();
void cleanUpThreads();

#endif