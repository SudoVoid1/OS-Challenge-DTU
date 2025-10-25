#ifndef TIME_LOG_H
#define TIME_LOG_H
#include <stdint.h>
#include <time.h>
#include <unistd.h>
#include <stdio.h>
#include <pthread.h>

static inline uint64_t now_ns(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000000ULL + (uint64_t)t.tv_nsec;
}
static inline double time_diff_ms(struct timespec start, struct timespec end) {
    return (end.tv_sec - start.tv_sec) * 1000.0 +
           (end.tv_nsec - start.tv_nsec) / 1e6;
}

static inline void log_request(FILE *logf, uint64_t answer, uint8_t p,
                               uint64_t start_ns, uint64_t end_ns) {
    if (!logf) return;
    fprintf(logf, "%lu,%u,%llu,%llu,%llu,%llu\n",
            (unsigned long)pthread_self(), p, start_ns, end_ns,
            end_ns - start_ns, answer);
    fflush(logf);
}
static inline void log_debug_ns(const char *label, uint8_t priority,
    uint64_t start_ns, uint64_t end_ns) {
    double elapsed_ms = (end_ns - start_ns) / 1e6;
    printf("[%u] %s took %.3f ms\n", priority, label, elapsed_ms);
}
#endif
