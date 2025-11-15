#include "../include/queue_fifo.h"
#include <pthread.h>
#include <stdatomic.h>
#include "../include/threadPool.h"
#include "../include/timelog.h"

// Global queue array (simple FIFO, no priority ordering)
static ThreadTask queue[QUEUE_SIZE];
static int front = 0;  // Index of front element
static int rear = -1;  // Index of rear element
static int numOfTasksInQueue = 0;

// Mutex and condition variable for thread synchronization
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t taskReady = PTHREAD_COND_INITIALIZER;

// Atomic value for max priority (not used in FIFO, but kept for compatibility)
atomic_int g_maxPriority;
extern FILE *g_logf;
extern volatile atomic_int shutdown_requested;

void initQueueFIFO()
{
    pthread_mutex_lock(&lock);
    numOfTasksInQueue = 0;
    front = 0;
    rear = -1;
    atomic_store(&g_maxPriority, 0);
    pthread_mutex_unlock(&lock);
}

void enqueueTaskFIFO(ThreadTask task)
{
    logQueueCapacityFIFO("Enqueue");
    
    pthread_mutex_lock(&lock);
    
    if (numOfTasksInQueue >= QUEUE_SIZE)
    {
        pthread_mutex_unlock(&lock);
        return;  // Queue is full
    }
    
    // Simple FIFO: add to rear
    rear = (rear + 1) % QUEUE_SIZE;
    queue[rear] = task;
    numOfTasksInQueue++;
    
    // Update max priority for compatibility (not used in FIFO)
    if (task.priority > atomic_load(&g_maxPriority))
    {
        atomic_store(&g_maxPriority, task.priority);
    }
    
    pthread_cond_signal(&taskReady);
    pthread_mutex_unlock(&lock);
}

ThreadTask dequeueTaskFIFO()
{
    logQueueCapacityFIFO("Dequeue");
    
    pthread_mutex_lock(&lock);
    
    // Wait until there is a task in the queue
    while (numOfTasksInQueue == 0 && !atomic_load(&shutdown_requested))
    {
        pthread_cond_wait(&taskReady, &lock);
    }
    
    // Check if shutdown was requested
    if (atomic_load(&shutdown_requested))
    {
        pthread_mutex_unlock(&lock);
        return (ThreadTask){.execute = NULL};  // sentinel task
    }
    
    // FIFO: remove from front
    ThreadTask task = queue[front];
    front = (front + 1) % QUEUE_SIZE;
    numOfTasksInQueue--;
    
    if (numOfTasksInQueue == 0)
    {
        atomic_store(&g_maxPriority, 0);
    }
    
    pthread_mutex_unlock(&lock);
    return task;
}

int higherPriorityExistsFIFO(int currentPriority)
{
    // FIFO doesn't check priority - always return 0 (no higher priority)
    (void)currentPriority;  // Unused
    return 0;
}

void wakeUpAllWaitingThreadsFIFO()
{
    pthread_mutex_lock(&lock);
    pthread_cond_broadcast(&taskReady);
    pthread_mutex_unlock(&lock);
}

void logQueueCapacityFIFO(const char *event)
{
    log_queue_depth(g_logf, event, numOfTasksInQueue);
}

int getQueueSizeFIFO()
{
    pthread_mutex_lock(&lock);
    int size = numOfTasksInQueue;
    pthread_mutex_unlock(&lock);
    return size;
}

