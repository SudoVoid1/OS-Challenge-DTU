#ifndef TIME_LOG_H
#define TIME_LOG_H
#include <stdint.h>
#include <time.h>
#include <unistd.h>
#include <stdio.h>
#include <pthread.h>
#include <sys/types.h> // Needed for getpid()
#include <inttypes.h>  // Add this include for PRIu64

static inline uint64_t now_ns(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000000ULL + (uint64_t)t.tv_nsec;
}

/* -------------------------------------------------------------------------- */
/*                               MULTITHREADING                               */
/* -------------------------------------------------------------------------- */

/*
 * Concurrency-aware worker ID logging:
 *
 * If _REENTRANT is defined (it is when -pthread is used),
 * we use the high-performance, in-memory, thread-safe logger.
 *
 * If it's not defined, we use the simple, direct-to-file logger.
 */
#ifdef _REENTRANT
#include <stdlib.h>
#include <string.h>
#include <stdatomic.h>

// Fixed-size log entry structure
typedef struct __attribute__((aligned(64)))
{
    uint64_t tid;
    uint64_t start_ns;
    uint64_t end_ns;
    uint64_t answer;
    uint8_t priority;
    uint8_t _padding[39]; // Pad to 64 bytes (cache line size)
} log_entry_t;

// Thread-local storage: fixed-size ring buffer
#define ENTRIES_PER_THREAD 16384 // 16K entries = 1MB per thread
typedef struct __attribute__((aligned(64)))
{
    log_entry_t entries[ENTRIES_PER_THREAD];
    _Atomic uint32_t count;
    char _padding[64 - sizeof(_Atomic uint32_t)];
} thread_log_buffer_t;

extern __thread thread_log_buffer_t g_thread_log_buffer;

// Global list now stores COPIES of the data (heap-allocated)
typedef struct thread_buffer_node
{
    log_entry_t *entries_copy; // Heap-allocated copy of entries
    uint32_t count;            // Number of entries
    struct thread_buffer_node *next;
} thread_buffer_node_t;

extern pthread_mutex_t g_buffer_list_mutex;
extern thread_buffer_node_t *g_buffer_list_head;

// Initialize the logging system
static inline void log_init(void)
{
    g_buffer_list_head = NULL;
}

// Cleanup thread buffer: copy to heap before thread exits
static inline void thread_log_cleanup(void)
{
    uint32_t count = atomic_load_explicit(&g_thread_log_buffer.count, memory_order_acquire);

    if (count == 0)
        return; // Nothing to save

    // Allocate heap memory for the entries
    log_entry_t *copy = malloc(sizeof(log_entry_t) * count);
    if (!copy)
        return;

    // Copy the entries to heap
    memcpy(copy, g_thread_log_buffer.entries, sizeof(log_entry_t) * count);

    // Add to global list
    pthread_mutex_lock(&g_buffer_list_mutex);
    thread_buffer_node_t *node = malloc(sizeof(thread_buffer_node_t));
    if (node)
    {
        node->entries_copy = copy;
        node->count = count;
        node->next = g_buffer_list_head;
        g_buffer_list_head = node;
    }
    else
    {
        free(copy);
    }
    pthread_mutex_unlock(&g_buffer_list_mutex);
}

// Dump all thread-local buffers to file
static inline void log_dump_to_file(FILE *logf)
{
    if (!logf)
        return;

    // Write CSV header
    fprintf(logf, "tid,priority,start_ns,end_ns,duration_ns,answer\n");

    pthread_mutex_lock(&g_buffer_list_mutex);

    thread_buffer_node_t *node = g_buffer_list_head;
    while (node != NULL)
    {
        // Write all entries from this thread's heap copy
        for (uint32_t i = 0; i < node->count; i++)
        {
            log_entry_t *e = &node->entries_copy[i];
            fprintf(logf, "%lu,%u,%" PRIu64 ",%" PRIu64 ",%" PRIu64 ",%" PRIu64 "\n",
                    (unsigned long)e->tid,
                    e->priority,
                    e->start_ns,
                    e->end_ns,
                    e->end_ns - e->start_ns,
                    e->answer);
        }

        node = node->next;
    }

    pthread_mutex_unlock(&g_buffer_list_mutex);
    fflush(logf);
}

// Cleanup all buffers
static inline void log_cleanup(void)
{
    pthread_mutex_lock(&g_buffer_list_mutex);

    thread_buffer_node_t *node = g_buffer_list_head;
    while (node != NULL)
    {
        thread_buffer_node_t *next = node->next;
        if (node->entries_copy)
        {
            free(node->entries_copy);
        }
        free(node);
        node = next;
    }
    g_buffer_list_head = NULL;

    pthread_mutex_unlock(&g_buffer_list_mutex);
}

// Log a request (lock-free, no allocations, no formatting!)
static inline void log_request(FILE *logf, uint64_t answer, uint8_t p,
                               uint64_t start_ns, uint64_t end_ns)
{
    (void)logf;

    // Get next slot using atomic fetch-add (lock-free!)
    uint32_t idx = atomic_fetch_add_explicit(&g_thread_log_buffer.count, 1, memory_order_relaxed);

    // If buffer full, silently drop
    if (__builtin_expect(idx >= ENTRIES_PER_THREAD, 0))
        return;

    // Write directly to the pre-allocated entry
    log_entry_t *e = &g_thread_log_buffer.entries[idx];
    e->tid = (uint64_t)pthread_self();
    e->start_ns = start_ns;
    e->end_ns = end_ns;
    e->answer = answer;
    e->priority = p;
}

#else

/* -------------------------------------------------------------------------- */
/*                        MULTIPROCESSING AND BASELINE                        */
/* -------------------------------------------------------------------------- */

#define GET_WORKER_ID() ((unsigned long)getpid())

static inline void log_request(FILE *logf, uint64_t answer, uint8_t p,
                               uint64_t start_ns, uint64_t end_ns)
{
    if (!logf)
        return;

    // Simple, direct-to-file logging
    fprintf(logf, "%lu,%u,%" PRIu64 ",%" PRIu64 ",%" PRIu64 ",%" PRIu64 "\n",
            GET_WORKER_ID(), // This is the PID
            p,
            start_ns,
            end_ns,
            end_ns - start_ns,
            answer);

    // In multiprocessing, fflush is still good
    fflush(logf);
}

#endif // _REENTRANT

#endif // TIME_LOG_H
