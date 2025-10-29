#ifndef THREADPOOL_H
#define THREADPOOL_H

#include <pthread.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>

#define NUM_CORES_DEFAULT = 1

void* work(void* a);

void createThreadPool();



#endif