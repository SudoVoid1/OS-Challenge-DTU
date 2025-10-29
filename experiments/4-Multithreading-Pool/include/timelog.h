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

static inline void log_request(FILE *logf, uint64_t answer, uint8_t p,
                               uint64_t start_ns, uint64_t end_ns) {
    if (!logf) return;
    fprintf(logf, "%lu,%u,%llu,%llu,%llu,%llu\n",
            (unsigned long)pthread_self(), p, start_ns, end_ns,
            end_ns - start_ns, answer);
    fflush(logf);
}
#endif
