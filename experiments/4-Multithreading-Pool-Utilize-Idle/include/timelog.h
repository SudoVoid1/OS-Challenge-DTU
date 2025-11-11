#ifndef TIME_LOG_H
#define TIME_LOG_H

#include "common.h"
extern FILE *g_logf;

static inline uint64_t now_ns(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000000ULL + (uint64_t)t.tv_nsec;
}

static inline void log_request(FILE *logf, uint64_t answer, uint8_t p,
                               uint64_t start_ns, uint64_t end_ns) {
    if (!logf) return;
    fprintf(logf, "%lu,%u,%" PRIu64 ",%" PRIu64 ",%" PRIu64 ",%" PRIu64 "\n",
                (unsigned long)pthread_self(), p, start_ns, end_ns,
                end_ns - start_ns, answer);
    fflush(logf);
}

// Logs queue depth at enqueue or dequeue
static inline void log_queue_depth(FILE *logf, const char *event, int depth) {
    if (!logf) return;
    fprintf(logf, "METRIC, QUEUEOP: %s, QUEUEDEPTH: %d, TIMEOFEVENT: %" PRIu64 "\n", event, depth, now_ns());
    fflush(logf);
}

// Logs thread idle time at shutdown
static inline void log_thread_idle(FILE *logf, int threadId, uint64_t idle_start ,uint64_t idle_end) {
    if (!logf) return;
    fprintf(g_logf, "METRIC, THREADID: %d, TOTALIDETIME:%" PRIu64 ", STARTIDLETIME:%" PRIu64 ", ENDIDLETIME:%" PRIu64 "\n", threadId, idle_end - idle_start, idle_start ,idle_end);
    fflush(logf);
}


#endif
