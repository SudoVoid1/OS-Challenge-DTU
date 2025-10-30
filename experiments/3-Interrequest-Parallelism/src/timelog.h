#ifndef TIME_LOG_H
#define TIME_LOG_H
#include <stdint.h>
#include <time.h>
#include <unistd.h>
#include <stdio.h>
#include <pthread.h>
#include <sys/types.h> // Needed for getpid()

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
#include <stdlib.h> // For malloc/realloc/free
#include <string.h> // For memcpy

// Initialize globals for the in-memory logger
static pthread_mutex_t g_log_mutex = PTHREAD_MUTEX_INITIALIZER;
static char *g_log_buffer = NULL;        // The global in-memory buffer
static size_t g_log_buffer_size = 0;     // Current number of bytes used
static size_t g_log_buffer_capacity = 0; // Total allocated size

// 2MB initial buffer size
#define INITIAL_LOG_CAPACITY (2 * 1024 * 1024)
// Max log line size
#define MAX_LOG_LINE_SIZE 512

// Initialize the in-memory log buffer.
static inline void log_init(void)
{
    g_log_buffer = (char *)malloc(INITIAL_LOG_CAPACITY);
    if (g_log_buffer == NULL)
    {
        perror("Failed to initialize log buffer");
        g_log_buffer_capacity = 0;
    }
    else
    {
        g_log_buffer_capacity = INITIAL_LOG_CAPACITY;
    }
    // Set size to 0
    g_log_buffer_size = 0;
}

// Dump the in-memory log buffer to the given file.
static inline void log_dump_to_file(FILE *logf)
{
    if (logf && g_log_buffer && g_log_buffer_size > 0)
    {
        printf("Dumping log buffer to file...\n");
        // Write the header first
        fprintf(logf, "tid,priority,start_ns,end_ns,duration_ns,answer\n");
        // Dump the entire buffer in one system call
        fwrite(g_log_buffer, 1, g_log_buffer_size, logf);
    }
}

// Cleanup the in-memory log buffer.
static inline void log_cleanup(void)
{
    if (g_log_buffer)
    {
        free(g_log_buffer);
        g_log_buffer = NULL;
    }
}

// Log a request to the in-memory buffer in a thread-safe manner.
static inline void log_request(FILE *logf, uint64_t answer, uint8_t p,
                               uint64_t start_ns, uint64_t end_ns)
{
    // Format the line into a temporary stack buffer (very fast)
    char line_buffer[MAX_LOG_LINE_SIZE];
    int line_len = snprintf(line_buffer, MAX_LOG_LINE_SIZE,
                            "%lu,%u,%llu,%llu,%llu,%llu\n",
                            (unsigned long)pthread_self(), // GET_WORKER_ID
                            p,
                            start_ns,
                            end_ns,
                            end_ns - start_ns,
                            answer);

    if (line_len < 0)
        return; // snprintf error

    // Lock the global buffer to append the line
    pthread_mutex_lock(&g_log_mutex);

    // Check if we have enough space. If not, grow the buffer.
    if (g_log_buffer_size + line_len >= g_log_buffer_capacity)
    {

        printf("Growing log buffer from %zu to accommodate %d more bytes...\n",
               g_log_buffer_capacity, line_len);

        // Double the capacity (or set to new size if that's bigger)
        size_t new_capacity = g_log_buffer_capacity * 2;
        if (new_capacity < g_log_buffer_size + line_len)
        {
            new_capacity = g_log_buffer_size + line_len + INITIAL_LOG_CAPACITY;
        }

        char *new_buffer = (char *)realloc(g_log_buffer, new_capacity);
        if (new_buffer == NULL)
        {
            // Out of memory, we can't log this.
            perror("realloc log buffer failed");
            pthread_mutex_unlock(&g_log_mutex);
            return;
        }
        g_log_buffer = new_buffer;
        g_log_buffer_capacity = new_capacity;
    }

    // Append the new line (fast memory copy)
    memcpy(g_log_buffer + g_log_buffer_size, line_buffer, line_len);
    g_log_buffer_size += line_len;

    // Unlock. The mutex was held for only a few nanoseconds.
    pthread_mutex_unlock(&g_log_mutex);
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
    fprintf(logf, "%lu,%u,%llu,%llu,%llu,%llu\n",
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
