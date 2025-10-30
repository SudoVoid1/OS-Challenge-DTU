#ifndef COMMON_H
#define COMMON_H

// Standard types and utilities
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <signal.h>
#include <errno.h>
#include <unistd.h>
#include <inttypes.h>
// Threading and atomics
#include <pthread.h>
#include <stdatomic.h>

// Networking
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/wait.h>

// Time
#include <time.h>

#endif