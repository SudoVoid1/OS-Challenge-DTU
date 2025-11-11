#ifndef QUEUE_H
#define QUEUE_H

#include "common.h"

#define QUEUE_SIZE 1024

typedef enum{
    CLIENT_TASK,
    BRUTEFORCE_TASK
} TaskType;

typedef struct{
    TaskType type;
    int priority;
    void (*execute)(void*);
    void* data;
    int resumable;
} ThreadTask;

void initQueue();
void enqueueTask(ThreadTask task);
ThreadTask dequeueTask();
int higherPriorityExists(int currentPriority);
void wakeUpAllWaitingThreads();
void logQueueCapacity(const char *event);
#endif