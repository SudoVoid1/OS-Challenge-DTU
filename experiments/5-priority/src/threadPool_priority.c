#include "../include/threadPool.h"
#include "../include/handleRequest.h"
#include "../include/queue.h"
#include "../include/timelog.h"
#include "../include/signals.h"
#include <unistd.h>  // for usleep

ThreadPool g_threadPool;

/**
 * @brief The routine that each worker thread runs (Priority version - no preemption)
 */
void *workTask(void *arg)
{
    long threadId = *(long *)arg;
    free(arg);

    while (!atomic_load(&shutdown_requested))
    {
        // Log idle time
        uint64_t idle_start = now_ns();
        ThreadTask t = dequeueTask();
        uint64_t idle_end = now_ns();
        log_thread_idle(g_logf, threadId, idle_start, idle_end);

        // If sentinel task received, exit
        if (t.execute == NULL)
            break;

        // Priority queue: No preemption check - just execute
        // (Unlike preemptive version, we don't check higherPriorityExists)
        t.execute(t.data);
    }
    return NULL;
}

/**
 * @brief  Creates a thread pool
 */
void createThreadPool()
{
    atomic_store(&shutdown_requested, 0);

    long num_cores = sysconf(_SC_NPROCESSORS_ONLN);
    printf("Detected %ld CPU cores\n", num_cores);

    if (num_cores < 4)
    {
        printf("Warning: Detected less than 4 CPU cores, defaulting to 4 threads.\n");
        num_cores = 4;
    }

    g_threadPool.num_workers = num_cores;
    g_threadPool.workers = malloc(sizeof(pthread_t) * num_cores);

    for (long i = 0; i < num_cores; i++)
    {
        long *threadID = malloc(sizeof(long));
        *threadID = i;
        pthread_create(&g_threadPool.workers[i], NULL, workTask, threadID);
    }
    printf("Spawned %ld worker threads\n", num_cores);
}

/**
 * @brief  Cleanup threads
 */
void cleanUpThreads()
{
    printf("\nShutting down server...\n");
    
    // First, stop accepting new connections (already done by main loop breaking)
    // Now wait for all queued tasks to be processed
    printf("Waiting for queued tasks to complete...\n");
    int queue_size;
    int wait_count = 0;
    const int max_wait = 1000;  // Maximum wait iterations (10 seconds if 10ms sleep)
    
    while ((queue_size = getQueueSize()) > 0 && wait_count < max_wait)
    {
        if (wait_count % 100 == 0)  // Print every second
        {
            printf("Waiting for %d tasks in queue to complete...\n", queue_size);
        }
        usleep(10000);  // Sleep 10ms
        wait_count++;
    }
    
    if (queue_size > 0)
    {
        printf("Warning: %d tasks still in queue after wait, forcing shutdown...\n", queue_size);
    }
    else
    {
        printf("All queued tasks completed.\n");
    }
    
    // Now signal shutdown and wait for threads to finish
    atomic_store(&shutdown_requested, 1);
    wakeUpAllWaitingThreads();
    
    // Send sentinel tasks to wake up any threads waiting in dequeue
    for (long i = 0; i < g_threadPool.num_workers; i++)
    {
        ThreadTask sentinel = {.execute = NULL};
        enqueueTask(sentinel);
    }
    
    // Wait for all threads to finish
    for (long i = 0; i < g_threadPool.num_workers; i++)
    {
        pthread_join(g_threadPool.workers[i], NULL);
    }
    printf("Server joined all the threads.\n");
    free(g_threadPool.workers);
    printf("Server freed the threads.\n");
}

