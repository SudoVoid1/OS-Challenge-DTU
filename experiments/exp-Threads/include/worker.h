// worker.h
#pragma once

#include <pthread.h>
#include "priorityQueue.h"
#include <stdatomic.h>

#define MAX_COMPLETED 1000

void* worker_loop(void* arg);

extern pthread_mutex_t completed_mutex;
extern QueuedRequest* completed_requests[MAX_COMPLETED];
extern int completed_count;
extern atomic_int active_requests;
