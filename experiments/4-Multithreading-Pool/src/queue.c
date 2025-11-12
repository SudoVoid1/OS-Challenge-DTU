#include "../include/queue.h"
#include <pthread.h>
#include <stdatomic.h>
#include "../include/threadPool.h"
#include "../include/timelog.h"

static ThreadTask queue[QUEUE_SIZE];
static int numOfTasksInQueue = 0;

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t taskReady = PTHREAD_COND_INITIALIZER;

// A atomic value to store the maxPriority task in the queue (the top node's priority)
// Used to signal to threads to switch to higher priority task
atomic_int g_maxPriority;

/**
 * @brief   Initalizes the queue capacity and max priority
 *
 * @return  void                

 */
void initQueue(){
    pthread_mutex_lock(&lock);
    numOfTasksInQueue = 0;
    atomic_store(&g_maxPriority, 0);
    pthread_mutex_unlock(&lock);
}

/**
 * @brief   A helper function for heapifyUp/Down that swaps the position of two tasks on the heap. 
 *
 * @param   ThreadTask* a        A pointer to a task on the heap (a node), see queue.h for struct infomation.
 * @param   ThreadTask* b        A pointer to a task on the heap (a node), see queue.h for struct infomation.
 * @return  void                 
 */
static void swap(ThreadTask* a, ThreadTask* b) {
    ThreadTask temp = *a;
    *a = *b;
    *b = temp;
    return;
}

/**
 * @brief   A helper function for enqueue that ensures the max-heap structure is preserved when adding a new task. 
 *
 * @param   int     The index of the node being inserted (usually will be the last slot)
 * @return  void                 
 */
static void heapifyUp(int index){
    while (index > 0) {
        int parent = (index - 1) / 2; // Get parent of the node (ThreadTask)
        if (queue[index].priority > queue[parent].priority) { // Compare the parent's priority to the child 
            swap(&queue[index], &queue[parent]); // Swap on higher priority
            index = parent; // continue up the heap
        } else {
            break; // The heap structure is preserved, so exit
        }
    }
}

/**
 * @brief   A helper function for dequeue that ensures the max-heap structure is preserved when removed the max priority task. 
 *
 * @param   int     The index of the node being extracted (usually will be 0 or the top node)
 * @return  void                 
 */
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

/**
 * @brief   Function to enqueue new tasks to the heap, by first locking the heap (to prevent race conditions) and then by calling
 *          heapifyUp from the newly inserted task at the bottom of the heap.
 *
 * @param   ThreadTask     The new task to add to the heap.
 * @return  void                 
 */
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
        logQueueCapacity("Enqueue");
        pthread_cond_signal(&taskReady); // Signal to the threads there is work to do
        pthread_mutex_unlock(&lock); // Unlock the queue so the threads can access it 
    } 
    
}

/**
 * @brief   Function to dequeue new tasks from the heap, by first locking the heap (to prevent race conditions), extracting the top (max priority),
 *          and then by calling heapifyDown from new max.
 *
 * @return  ThreadTask  The task with the highest priority (top of the heap)               
 */
ThreadTask dequeueTask(){
    pthread_mutex_lock(&lock); // Lock queue to prevent race conditions (ie only this thread can access the queue's data) 
    while(numOfTasksInQueue == 0 && !atomic_load(&shutdown_requested)){
        pthread_cond_wait(&taskReady, &lock);
    }
    if (atomic_load(&shutdown_requested)) {
        pthread_mutex_unlock(&lock);
        return (ThreadTask){ .execute = NULL }; // sentinel task
    }

    ThreadTask top = queue[0]; // Grab the highest priority task
    queue[0] = queue[--numOfTasksInQueue]; // Make 2nd highest priority the new highest
    heapifyDown(0); // Heapify down to ensure priority heap structure
    logQueueCapacity("Dequeue");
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

void wakeUpAllWaitingThreads() {
    pthread_mutex_lock(&lock);
    pthread_cond_broadcast(&taskReady);
    pthread_mutex_unlock(&lock);
}
void logQueueCapacity(const char *event){
    log_queue_depth(g_logf, event, numOfTasksInQueue);
}