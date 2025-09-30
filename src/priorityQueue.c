#include "../include/priorityQueue.h"
#include <stdlib.h>

QueuedRequest* request_queue[MAX_QUEUE_SIZE];
int queue_size = 0;

void enqueue_request(QueuedRequest *new_req){
    return;

}

QueuedRequest* dequeue_request() {
    //if the queue is empty, just return a null pointer
    if (queue_size == 0) {
        return NULL;
    }
    // if the queue isnt empty, return a pointer to the next item in the queue. (then decrease the size)
    else {
        return request_queue[--queue_size];
    }
}