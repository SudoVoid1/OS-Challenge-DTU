#ifndef HANDLEREQUEST_H
#define HANDLEREQUEST_H

#include "requestPacket.h"
#include "common.h"

typedef struct{
    int client_fd;
    uint8_t requestBuff[PACKET_REQUEST_SIZE];
} ClientRequestData;

typedef struct {
    uint8_t hash[32];
    uint64_t current;
    uint64_t end;
    uint64_t chunkSize;
    uint64_t answer;
    int priority;
    int found;
    int client_fd;
    int active;
    pthread_mutex_t lock;
} BruteForceData;

int handleRequest(int client_fd);

#endif