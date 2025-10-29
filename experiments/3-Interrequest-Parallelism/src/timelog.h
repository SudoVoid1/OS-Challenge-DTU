#ifndef TIME_LOG_H
#define TIME_LOG_H
#include <stdint.h>
#include <time.h>
#include <unistd.h>
#include <stdio.h>
#include <pthread.h>
#include <sys/types.h> // Needed for getpid()

/*
 * Concurrency-aware worker ID logging:
 *
 * If _REENTRANT is defined (it is when -pthread is used),
 * we are in the multithreaded build, so we log the thread ID.
 *
 * If it's not defined, we are in the multiprocessing build,
 * so we log the process ID.
 */
#ifdef _REENTRANT
/* --- Multithreading Version --- */
// Use a mutex to protect log file writes
static pthread_mutex_t g_log_mutex = PTHREAD_MUTEX_INITIALIZER;
// Get the thread ID
#define GET_WORKER_ID() ((unsigned long)pthread_self())
// Lock/Unlock functions
#define LOCK_LOG_FILE() pthread_mutex_lock(&g_log_mutex)
#define UNLOCK_LOG_FILE() pthread_mutex_unlock(&g_log_mutex)
#else
/* --- Multiprocessing Version --- */
// Get the process ID
#define GET_WORKER_ID() ((unsigned long)getpid())
// No lock needed for separate processes, just fflush
#define LOCK_LOG_FILE()
#define UNLOCK_LOG_FILE()
#endif

static inline uint64_t now_ns(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000000ULL + (uint64_t)t.tv_nsec;
}

static inline void log_request(FILE *logf, uint64_t answer, uint8_t p,
                               uint64_t start_ns, uint64_t end_ns)
{
    if (!logf)
        return;

    // Lock the file (for thread-safe version)
    LOCK_LOG_FILE();

    // Use GET_WORKER_ID() macro and %llu for uint64_t
    fprintf(logf, "%lu,%u,%llu,%llu,%llu,%llu\n",
            GET_WORKER_ID(), // This is now context-aware (PID or TID)
            p,
            start_ns,
            end_ns,
            end_ns - start_ns,
            answer);

    fflush(logf); // Flush is critical for all models

    // Unlock the file (for thread-safe version)
    UNLOCK_LOG_FILE();
}
#endif
