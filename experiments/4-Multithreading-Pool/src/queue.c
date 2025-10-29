#include "../include/queue.h"
#include <pthread.h>
#include <sys/_pthread/_pthread_cond_t.h>

static ThreadTask queue[QUEUE_SIZE];
static int numOfTasksInQueue = 0;

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t taskReady = PTHREAD_COND_INITIALIZER;

void initQueue(){
    pthread_mutex_lock(&lock);
    numOfTasksInQueue = 0;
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

    pthread_mutex_unlock(&lock); // Unlock the queue so the threads can access it 
    return top;
}

int higherPriorityExists(int currentPriority){
    pthread_mutex_lock(&lock);  
    int found = 0;
    for (int i = 0; i < numOfTasksInQueue; i++){  // Search only through existing entries
        if (queue[i].priority > currentPriority){
            found = 1;
            break;
        }
    }
    pthread_mutex_unlock(&lock);
    return found;
}


