#include "../include/priorityQueue.h"
#include <stdlib.h>


QueuedRequest* request_heap[MAX_HEAP_SIZE];
int heap_size = 0;

static void swapNodes(int i, int j) {
    QueuedRequest* temp = request_heap[i];
    request_heap[i] = request_heap[j];
    request_heap[j] = temp;
}

static void heapifyUp(int index) {
    while (index > 0) {
        int parent = (index - 1) / 2;
        if (request_heap[index]->req.priority > request_heap[parent]->req.priority) {
            swapNodes(index, parent);
            index = parent;
        } else {
            break;
        }
    }
}

static void heapifyDown(int index) {
    while (1) {
        int left = 2 * index + 1;
        int right = 2 * index + 2;
        int largest = index;

        if (left < heap_size && request_heap[left]->req.priority > request_heap[largest]->req.priority)
            largest = left;
        if (right < heap_size && request_heap[right]->req.priority > request_heap[largest]->req.priority)
            largest = right;

        if (largest != index) {
            swapNodes(index, largest);
            index = largest;
        } else {
            break;
        }
    }
}


void insertPriority(QueuedRequest* new_req) {
    if (heap_size >= MAX_HEAP_SIZE){
        return; // TODO: handle to many request if it occurs
    }
    else{
        request_heap[heap_size] = new_req;
        heapifyUp(heap_size);
        heap_size++;
    }
}

QueuedRequest* extractMaxPriority() {
    // If no more items on the heap then extractMax returns nothing.
    if (heap_size == 0) {
        return NULL; 
    }
    //Else, we grab the top item (the highest priority, reduce the size, and heapify (i.e restructure the heap properties)
    else{
        QueuedRequest* top = request_heap[0];
        request_heap[0] = request_heap[--heap_size];
        heapifyDown(0);
        return top;
    }
}