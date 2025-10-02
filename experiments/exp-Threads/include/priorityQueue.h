#pragma once
#include "./requestPacket.h"
#include <pthread.h>

#define MAX_HEAP_SIZE 1024

typedef struct {
    RequestPacket req;
    int client_fd;
    int ready;
    uint64_t answer_BE;
} QueuedRequest;

extern QueuedRequest* request_heap[MAX_HEAP_SIZE];
extern int heap_size;

extern pthread_cond_t heap_not_empty;
extern pthread_mutex_t heap_mutex;

void insertPriority(QueuedRequest* new_req);
QueuedRequest* extractMaxPriority();