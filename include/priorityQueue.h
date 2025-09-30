#pragma once
#include "./requestPacket.h"

#define MAX_HEAP_SIZE 1024

typedef struct {
    RequestPacket req;
    int client_fd;
} QueuedRequest;

extern QueuedRequest* request_heap[MAX_HEAP_SIZE];
extern int queue_size;

void insertPriority(QueuedRequest* new_req);
QueuedRequest* extractMaxPriority();