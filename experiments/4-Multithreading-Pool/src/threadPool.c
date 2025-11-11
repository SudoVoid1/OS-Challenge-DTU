#include "../include/threadPool.h"
#include "../include/queue.h"
#include "../include/timelog.h"

ThreadPool g_threadPool;
volatile atomic_int shutdown_requested = 0;
/**
 * @brief   
 *
 * @param   void* arg           xyz    
 * @return  void*               Status of the function
 * @retval                      Failed to get all the data in the clients request
 
 */
void* workTask(void* arg) {
    long threadId = *(long*)arg;
    free(arg);

    while (!atomic_load(&shutdown_requested)) {
        uint64_t idle_start = now_ns();
        ThreadTask t = dequeueTask();
        uint64_t idle_end = now_ns();
        log_thread_idle(g_logf, threadId, idle_start, idle_end);
        
        if (t.execute == NULL) break;

        if (higherPriorityExists(t.priority) && t.resumable) {
            enqueueTask(t);
            continue;
        }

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
void createThreadPool() {
    atomic_store(&shutdown_requested, 0);
    long num_cores = sysconf(_SC_NPROCESSORS_ONLN); // Gets the amount of CPU cores available to use
    if (num_cores < 1) num_cores = 1; // Fallback to 1 if error

    // Allocates the correspondiong amount of threads
    g_threadPool.num_workers = num_cores;
    g_threadPool.workers = malloc(sizeof(pthread_t) * num_cores);

    for (long i = 0; i < num_cores; i++) {
        long* threadID = malloc(sizeof(long));
        *threadID = i;
        //Creates the threads with the thread routine define in workTask.
        /*
            pthread_create takes 
                - A pointer to a pthread_t variable to store the thread id (allocated above with malloc)
                - Thread attributes (none in this case)
                - A function pointer to a thread routine
                - Thread arguments (could eventually pass a shared cache or somthing)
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
void cleanUpThreads() {
    atomic_store(&shutdown_requested, 1);
    wakeUpAllWaitingThreads();
    for (long i = 0; i < g_threadPool.num_workers; i++) {
        pthread_join(g_threadPool.workers[i], NULL);
    }
    printf("\nServer joined all the threads.\n");
    free(g_threadPool.workers);
    printf("\nServer freed the threads.\n");
}