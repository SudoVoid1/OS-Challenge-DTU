#include "../include/threadPool.h"
#include "../include/handleRequest.h"
#include "../include/queue.h"
#include "../include/signals.h"
#include "../include/timelog.h"

ThreadPool g_threadPool;

/**
 * @brief The routine that each worker thread runs to process tasks from the queue.
 *
 * @param arg A pointer to the thread ID (long*)
 * @return void*
 */
void *workTask(void *arg)
{

    // cast arg to long threadId
    long threadId = *(long *)arg;
    // free the arg memory
    free(arg);

    // Main worker loop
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

        // If a higher priority task exists, re-enqueue this task if resumable
        if (higherPriorityExists(t.priority) && t.resumable)
        {
            enqueueTask(t);
            continue;
        }

        // Execute the task
        t.execute(t.data);
    }
    printf("[Thread %lu] Exiting workTask\n", (unsigned long)pthread_self());
    return NULL;
}

/**
 * @brief  Creates a thread pool for the server to use based on the amount of available processors.
 *
 * @return  void
 */
void createThreadPool()
{

    // Initialize shutdown flag
    atomic_store(&shutdown_requested, 0);

    // Get number of available processors
    long num_cores = sysconf(_SC_NPROCESSORS_ONLN);
    printf("Detected %ld CPU cores\n", num_cores);

    if (num_cores < 4)
    {
        printf("Warning: Detected less than 4 CPU cores, defaulting to 4 threads (like the Vagrantfile describes).\n");
        num_cores = 4; // Fallback to 4 if error
    }

    // Allocates the corresponding amount of threads
    g_threadPool.num_workers = num_cores;
    g_threadPool.workers = malloc(sizeof(pthread_t) * num_cores);

    // Create each worker thread
    for (long i = 0; i < num_cores; i++)
    {
        long *threadID = malloc(sizeof(long));
        *threadID = i;
        // Creates the threads with the thread routine define in workTask.
        /*
            pthread_create takes
                - A pointer to a pthread_t variable to store the thread id (allocated above with malloc)
                - Thread attributes (none in this case)
                - A function pointer to a thread routine
                - Thread arguments (like threadId here)
        */
        pthread_create(&g_threadPool.workers[i], NULL, workTask, threadID);
    }
    printf("Spawned %ld worker threads\n", num_cores);
}

/**
 * @brief  Signals to the threads to shutdown and then join them all to be free'd
 *
 * @return  void
 */
void cleanUpThreads()
{
    atomic_store(&shutdown_requested, 1);
    wakeUpAllWaitingThreads();
    for (long i = 0; i < g_threadPool.num_workers; i++)
    {
        pthread_join(g_threadPool.workers[i], NULL);
    }
    printf("\nServer joined all the threads.\n");
    free(g_threadPool.workers);
    printf("\nServer freed the threads.\n");
}
