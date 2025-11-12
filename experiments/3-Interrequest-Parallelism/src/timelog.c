// src/timelog.c
#include "timelog.h"

// Define the global variables declared as extern in timelog.h
// These are the ONLY things that need to be in this .c file
// All functions are static inline in the header

#ifdef _REENTRANT
// Thread-local buffer (one per thread)
__thread thread_log_buffer_t g_thread_log_buffer = {.count = 0};

// Global list head for collecting thread buffers
thread_buffer_node_t *g_buffer_list_head = NULL;

// Mutex to protect the global list
pthread_mutex_t g_buffer_list_mutex = PTHREAD_MUTEX_INITIALIZER;
#endif