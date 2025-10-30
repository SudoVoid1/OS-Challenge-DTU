#include "../include/threadpool.h"
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h> // for sysconf

// This is the main function for all worker threads
static void *thread_pool_worker(void *arg)
{
    thread_pool_t *pool = (thread_pool_t *)arg;
    thread_task_t task;

    while (1)
    {

        // --- Get a task from the queue ---
        // Lock the queue mutex
        // Why is this lock necessary?
        // -> Because multiple threads (main + workers) access the queue
        // -> We must prevent race conditions
        pthread_mutex_lock(&(pool->lock));

        if (!pool->shutdown)
        {
            printf("Worker thread %lu waiting for tasks...\n", pthread_self());
        }
        else
        {
            printf("Worker thread %lu detected shutdown signal.\n", pthread_self());
        }

        // Wait on the condition variable if the queue is empty
        // -> We use a while loop for "spurious wakeups"
        while (pool->task_count == 0 && !pool->shutdown)
        {
            // pthread_cond_wait atomically unlocks the mutex and waits
            // When signaled, it re-acquires the mutex before returning
            pthread_cond_wait(&(pool->notify_task), &(pool->lock));
        }

        // If shutdown is signaled and queue is empty, exit thread
        if (pool->shutdown && pool->task_count == 0)
        {
            break; // Exit loop
        }

        // --- ADDED GRACEFUL SHUTDOWN CHECK ---
        // If shutdown is signaled, but the queue is NOT empty,
        // we should stop processing new tasks from the queue.
        if (pool->shutdown)
        {
            break; // Exit loop
        }

        // Get the next task from the circular buffer
        task.function = pool->queue[pool->head].function;
        task.argument = pool->queue[pool->head].argument;
        pool->head = (pool->head + 1) % pool->queue_size;
        pool->task_count--;

        printf("=============================================\n");

        printf("Worker thread %lu fetched task %p, remaining tasks: %d\n",
               pthread_self(), task.function, pool->task_count);

        // Signal that the queue is no longer full
        // This wakes up the main server thread if it's waiting
        // in thread_pool_add_task()
        pthread_cond_signal(&(pool->notify_non_full));

        // Signal that the queue might be empty (for shutdown)
        pthread_cond_signal(&(pool->notify_empty));

        // Unlock the mutex, other threads can now access the queue
        pthread_mutex_unlock(&(pool->lock));

        printf("Worker thread %lu executing task %p\n", pthread_self(), task.argument);

        // --- Execute the task ---
        // We run the task *outside* the critical section
        (task.function)(task.argument);
    }

    // Thread is exiting
    pthread_mutex_unlock(&(pool->lock)); // Unlock in case we broke from shutdown
    pthread_exit(NULL);
}

thread_pool_t *thread_pool_create(int thread_count, int queue_size)
{
    thread_pool_t *pool;

    // We only check queue_size, as thread_count = 0 is a valid
    // input that means "auto-detect".
    if (queue_size <= 0)
    {
        fprintf(stderr, "thread_pool_create: Invalid queue_size.\n");
        return NULL;
    }

    // Get number of online processors if thread_count is 0
    if (thread_count <= 0)
    {
        thread_count = (int)sysconf(_SC_NPROCESSORS_ONLN);
        if (thread_count <= 0)
            thread_count = 4; // Default fallback
        printf("Thread pool auto-detected %d threads.\n", thread_count);
    }

    // Allocate the pool structure
    if ((pool = (thread_pool_t *)malloc(sizeof(thread_pool_t))) == NULL)
    {
        goto err;
    }

    // Initialize pool fields
    pool->thread_count = thread_count;
    pool->queue_size = queue_size;
    pool->head = pool->tail = pool->task_count = 0;
    pool->shutdown = 0;

    // Allocate arrays for threads and queue
    pool->threads = (pthread_t *)malloc(sizeof(pthread_t) * thread_count);
    pool->queue = (thread_task_t *)malloc(sizeof(thread_task_t) * queue_size);

    // Initialize mutex and condition variables
    if (pthread_mutex_init(&(pool->lock), NULL) != 0 ||
        pthread_cond_init(&(pool->notify_task), NULL) != 0 ||
        pthread_cond_init(&(pool->notify_empty), NULL) != 0 ||
        pthread_cond_init(&(pool->notify_non_full), NULL) != 0 ||
        pool->threads == NULL || pool->queue == NULL)
    {
        // The above conditions check if any initialization/allocation failed
        goto err_free;
    }

    // --- Start the worker threads ---
    for (int i = 0; i < thread_count; i++)
    {
        if (pthread_create(&(pool->threads[i]), NULL, thread_pool_worker, (void *)pool) != 0)
        {
            // If thread creation fails, we must destroy the pool
            thread_pool_destroy(pool);
            return NULL;
        }
    }

    return pool;

err_free:
    // If we reach here, some initialization/allocation failed

    // Check and free allocated resources
    if (pool->threads)
        free(pool->threads);
    if (pool->queue)
        free(pool->queue);

    // Destroy CVs that were initialized
    pthread_mutex_destroy(&(pool->lock));
    pthread_cond_destroy(&(pool->notify_task));
    pthread_cond_destroy(&(pool->notify_empty));
    pthread_cond_destroy(&(pool->notify_non_full));
    free(pool);

err:
    perror("thread_pool_create");
    return NULL;
}

int thread_pool_add_task(thread_pool_t *pool, task_function_t function, void *argument)
{
    if (pool == NULL || function == NULL)
    {
        return -1;
    }

    pthread_mutex_lock(&(pool->lock));

    // Wait for space in the queue if it is full
    while (pool->task_count == pool->queue_size && !pool->shutdown)
    {
        printf("---");
        printf("Task queue is full, waiting for space...\n");
        // Wait atomically (unlocks, waits, re-locks)
        pthread_cond_wait(&(pool->notify_non_full), &(pool->lock));
    }

    // Check if pool is shutting down (either before or after wait)
    if (pool->shutdown)
    {
        pthread_mutex_unlock(&(pool->lock));
        return -1;
    }

    // Add task to the circular buffer
    // this is a kind of buffer where when we reach the end we go back to the start
    pool->queue[pool->tail].function = function;
    pool->queue[pool->tail].argument = argument;
    pool->tail = (pool->tail + 1) % pool->queue_size;
    pool->task_count++;

    // Signal *one* waiting worker thread that there is a new task

    // pthread_cond_signal() takes 1 argument:
    //      the condition variable to signal
    // here, notify_task is the CV (Condition Variable) that worker threads wait on
    pthread_cond_signal(&(pool->notify_task));

    pthread_mutex_unlock(&(pool->lock));

    return 0;
}

int thread_pool_destroy(thread_pool_t *pool)
{
    if (pool == NULL)
    {
        return -1;
    }

    pthread_mutex_lock(&(pool->lock));

    // Already shutting down
    if (pool->shutdown)
    {
        pthread_mutex_unlock(&(pool->lock));
        return -1;
    }

    // Set shutdown flag
    pool->shutdown = 1;

    // Wake up all worker threads (so they can check the shutdown flag)
    pthread_cond_broadcast(&(pool->notify_task));

    // Wake up the main thread if it's waiting in add_task
    pthread_cond_broadcast(&(pool->notify_non_full));

    // We unlock *immediately*
    pthread_mutex_unlock(&(pool->lock));

    // --- Join all worker threads ---
    // This will now happen immediately.
    // Threads that are *currently working* will finish their single task.
    // Threads that are *sleeping* will wake up, see `shutdown=1`, and exit.
    // Tasks left in the queue will be dropped (and memory-leaked, see below).
    printf("Joining worker threads...\n");
    for (int i = 0; i < pool->thread_count; i++)
    {
        printf("Joining thread %lu...\n", pool->threads[i]);
        pthread_join(pool->threads[i], NULL);
    }
    printf("All threads joined.\n");

    // --- Free all resources ---
    free(pool->threads);

    // --- NOTE: This "impolite" shutdown has a memory leak! ---
    // All the 'task_args' that were left in the queue
    // were malloc'd but will *not* be free'd.
    // For this assignment, that's fine. In production,
    // we would have to loop over the remaining queue items
    // and free(task->argument) here.
    free(pool->queue);

    // Destroy mutex and CVs
    pthread_mutex_destroy(&(pool->lock));
    pthread_cond_destroy(&(pool->notify_task));
    pthread_cond_destroy(&(pool->notify_empty));
    pthread_cond_destroy(&(pool->notify_non_full));

    // Free the pool structure itself
    free(pool);

    return 0;
}