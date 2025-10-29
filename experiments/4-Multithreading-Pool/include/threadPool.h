#ifndef THREADPOOL_H
#define THREADPOOL_H

#include <pthread.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdatomic.h>


#define NUM_CORES_DEFAULT = 1

typedef struct {
    pthread_t* workers;
    long num_workers;
} ThreadPool;


void* work(void* a);

void createThreadPool();

void cleanUpThreads();

#endif