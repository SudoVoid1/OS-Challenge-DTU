#ifndef QUEUE_FIFO_H
#define QUEUE_FIFO_H

#include "common.h"

#define QUEUE_SIZE 1024

typedef enum
{
    CLIENT_TASK,
    BRUTEFORCE_TASK
} TaskType;

typedef struct
{
    TaskType type;
    int priority;  // Stored but not used for ordering
    void (*execute)(void *);
    void *data;
    int resumable;
} ThreadTask;

extern atomic_int g_maxPriority;
extern FILE *g_logf;
extern volatile atomic_int shutdown_requested;

void initQueueFIFO();
void enqueueTaskFIFO(ThreadTask task);
ThreadTask dequeueTaskFIFO();
int higherPriorityExistsFIFO(int currentPriority);  // Always returns 0 for FIFO
void wakeUpAllWaitingThreadsFIFO();
void logQueueCapacityFIFO(const char *event);
int getQueueSizeFIFO();  // Get current number of tasks in queue

#endif

