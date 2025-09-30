#include "../include/priorityQueue.h"
#include <stdlib.h>
#include <pthread.h>

// The heap array and its current size
QueuedRequest* request_heap[MAX_HEAP_SIZE];
int heap_size = 0;

// Mutex and condition variable for thread-safe access
pthread_mutex_t heap_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t heap_not_empty = PTHREAD_COND_INITIALIZER;

/**
 * @brief Swap two nodes in the heap
 *
 * @param i Index of first node
 * @param j Index of second node
 */
static void swapNodes(int i, int j) {
    QueuedRequest* temp = request_heap[i];
    request_heap[i] = request_heap[j];
    request_heap[j] = temp;
}

/**
 * @brief Restore heap property by bubbling up
 *
 * @param index Index of the newly inserted node
 */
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

/**
 * @brief Restore heap property by bubbling down
 *
 * @param index Index of the root node after extraction
 */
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

/**
 * @brief Insert a new request into the priority heap
 *
 * @param new_req Pointer to the new QueuedRequest
 */
void insertPriority(QueuedRequest* new_req) {
    pthread_mutex_lock(&heap_mutex);

    if (heap_size >= MAX_HEAP_SIZE) {
        // Optionally log overflow
        pthread_mutex_unlock(&heap_mutex);
        return;
    }

    request_heap[heap_size] = new_req;
    heapifyUp(heap_size);
    heap_size++;

    pthread_cond_signal(&heap_not_empty);
    pthread_mutex_unlock(&heap_mutex);
}

/**
 * @brief Extract the highest-priority request from the heap
 *
 * @return Pointer to the extracted QueuedRequest, or NULL if heap is empty
 */
QueuedRequest* extractMaxPriority() {
    pthread_mutex_lock(&heap_mutex);

    if (heap_size == 0) {
        pthread_mutex_unlock(&heap_mutex);
        return NULL;
    }
    QueuedRequest* top = request_heap[0];
    request_heap[0] = request_heap[--heap_size];
    heapifyDown(0);

    pthread_mutex_unlock(&heap_mutex);
    return top;
}
