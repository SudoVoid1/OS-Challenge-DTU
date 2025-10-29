#ifndef THREADPOOL_H
#define THREADPOOL_H

#include <pthread.h>
#include <stddef.h> // for size_t

// --- Task Definition ---
// A task is a function pointer with a single 'void*' argument
typedef void (*task_function_t)(void *arg);

typedef struct
{
    task_function_t function; // Pointer to the function to execute
    void *argument;           // Argument to pass to the function
} thread_task_t;

// --- Thread Pool Structure ---
typedef struct
{
    pthread_mutex_t lock;       // Mutex for queue access
    pthread_cond_t notify_task; // Condition variable to signal new task

    // NEW: Condition variable to signal queue is NOT FULL
    pthread_cond_t notify_non_full;

    pthread_cond_t notify_empty; // Condition variable to signal queue empty (for shutdown)

    pthread_t *threads;   // Array of worker threads
    thread_task_t *queue; // The task queue (circular buffer)

    int thread_count; // Number of threads
    int queue_size;   // Max size of the queue
    int head;         // Queue head index
    int tail;         // Queue tail index
    int task_count;   // Current number of tasks in queue
    int shutdown;     // Flag to signal pool shutdown
} thread_pool_t;

/**
 * @brief   Create a new thread pool.
 * @param   thread_count    Number of worker threads.
 * @param   queue_size      Size of the task queue.
 * @return  thread_pool_t* Pointer to the new pool, or NULL on error.
 */
thread_pool_t *thread_pool_create(int thread_count, int queue_size);

/**
 * @brief   Add a new task to the thread pool's queue.
 * @param   pool        The thread pool.
 * @param   function    The function to execute.
 * @param   argument    The argument for the function.
 * @return  int         0 on success, -1 on error (e.g., pool is shutting down).
 */
int thread_pool_add_task(thread_pool_t *pool, task_function_t function, void *argument);

/**
 * @brief   Shut down and destroy the thread pool.
 * @param   pool        The thread pool to destroy.
 * @return  int         0 on success, -1 on error.
 */
int thread_pool_destroy(thread_pool_t *pool);

#endif // THREADPOOL_H
