#ifndef HANDLEREQUEST_H
#define HANDLEREQUEST_H

#include "requestPacket.h"
#include "common.h"

typedef struct
{
    int client_fd;
    uint8_t requestBuff[PACKET_REQUEST_SIZE];
} ClientRequestData;

/**
 * Structure representing a bruteforce request from a client.
 */
typedef struct
{
    uint8_t hash[32];     // Target hash to match
    uint64_t start;       // Start of full range
    uint64_t end;         // End of full range
    int priority;         // Request priority
    int client_fd;        // Client socket
    uint64_t answer;      // Answer if found
    atomic_int found;     // Flag: has any thread found the answer?
    atomic_int chunks_completed; // Counter: number of chunks that have completed
    atomic_int total_chunks;     // Total number of chunks for this request
    int active;           // Flag: is the request still active?
    pthread_mutex_t lock; // Protects answer/client_fd
} BruteForceRequest;

/**
 * Structure representing a chunk of the bruteforce search space.
 */
typedef struct
{
    uint64_t current;           // Start of this chunk
    uint64_t end;               // End of this chunk
    uint64_t chunkSize;         // Size of this chunk
    BruteForceRequest *request; // Pointer to shared request
} BruteForceData;

int handleRequest(int client_fd);

#endif