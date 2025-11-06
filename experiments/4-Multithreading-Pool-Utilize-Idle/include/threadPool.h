#ifndef THREADPOOL_H
#define THREADPOOL_H

#include "common.h"

#define NUM_CORES_DEFAULT = 1

typedef struct {
    pthread_t* workers;
    long num_workers;
} ThreadPool;


void* work(void* a);

void createThreadPool();

void cleanUpThreads();

#endif