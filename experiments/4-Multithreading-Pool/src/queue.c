#include "../include/queue.h"
#include <pthread.h>
#include <stdatomic.h>

static ThreadTask queue[QUEUE_SIZE];
static int numOfTasksInQueue = 0;

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t taskReady = PTHREAD_COND_INITIALIZER;


atomic_int g_maxPriority;

void initQueue(){
    pthread_mutex_lock(&lock);
    numOfTasksInQueue = 0;
    atomic_store(&g_maxPriority, 0);
    pthread_mutex_unlock(&lock);
}


static void swap(ThreadTask* a, ThreadTask* b) {
    ThreadTask temp = *a;
    *a = *b;
    *b = temp;
    return;
}

static void heapifyUp(int index){
    while (index > 0) {
        int parent = (index - 1) / 2; // Get parent of the node (ThreadTask)
        if (queue[index].priority > queue[parent].priority) { // Compare the parent to the child 
            swap(&queue[index], &queue[parent]); // Swap on higher priority
            index = parent;
        } else {
            break; // The heap structure is preserved, so exit
        }
    }
}

static void heapifyDown(int index){
    while (1) {
        int leftChild = 2 * index + 1;
        int rightChild = 2 * index + 2;
        int smallest = index;

        if (leftChild < numOfTasksInQueue && queue[leftChild].priority > queue[smallest].priority)
            smallest = leftChild;

        if (rightChild < numOfTasksInQueue && queue[rightChild].priority > queue[smallest].priority)
            smallest = rightChild;

        if (smallest != index) {
            swap(&queue[index], &queue[smallest]); 
            index = smallest;
        } else {
            break;
        }
    }
}

void enqueueTask(ThreadTask task){
    pthread_mutex_lock(&lock);
    if(numOfTasksInQueue >= QUEUE_SIZE){
        pthread_mutex_unlock(&lock); // Unlock queue for threads to access
        return; // Queue is full (shouldnt happen with current queue size)
    }else{
        // Update max priority if the new task is higher
        if (task.priority > atomic_load(&g_maxPriority)) {
            atomic_store(&g_maxPriority, task.priority);
        }

        queue[numOfTasksInQueue] = task; // Create a new entry at the bottom the heap
        heapifyUp(numOfTasksInQueue); // Heapify up to ensure priority heap structure (ie move the task up if its higher priority than parents)
        numOfTasksInQueue++; // Update the number of tasks 

        pthread_cond_signal(&taskReady); // Signal to the threads there is work to do
        pthread_mutex_unlock(&lock); // Unlock the queue so the threads can access it 
    } 
    
}

ThreadTask dequeueTask(){
    pthread_mutex_lock(&lock); // Lock queue to prevent race conditions (ie only this thread can access the queue's data) 
    while(numOfTasksInQueue == 0){
        pthread_cond_wait(&taskReady, &lock);
    }
    
    ThreadTask top = queue[0]; // Grab the highest priority task
    queue[0] = queue[--numOfTasksInQueue]; // Make 2nd highest priority the new highest
    heapifyDown(0); // Heapify down to ensure priority heap structure

    if (numOfTasksInQueue == 0) {
        atomic_store(&g_maxPriority, 0); // Reset maxPriority to 0
    } else {
        atomic_store(&g_maxPriority, queue[0].priority); // Take the top (max) value in the heap (the highest priority)
    }

    pthread_mutex_unlock(&lock); // Unlock the queue so the threads can access it 
    return top;
}

int higherPriorityExists(int currentPriority){
    return atomic_load(&g_maxPriority) > currentPriority;
}


