#pragma once
#include "./requestPacket.h"

#define MAX_QUEUE_SIZE 1024

typedef struct {
    RequestPacket req;
    int client_fd;
} QueuedRequest;

extern QueuedRequest* request_queue[MAX_QUEUE_SIZE];
extern int queue_size;

void enqueue_request(QueuedRequest* new_req);
QueuedRequest* dequeue_request();