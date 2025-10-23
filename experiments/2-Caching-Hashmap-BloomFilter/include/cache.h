#ifndef CACHE_H
#define CACHE_H

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include "../include/messages.h"
#include "../include/requestPacket.h"

#define HASH_INIT_CAPACITY 211
#define LOAD_FACTOR_THRESHOLD .6


typedef struct {
    RequestPacket clientRequest;
    uint64_t value;
    int occupied;
} CacheEntry;

extern CacheEntry *cache;
extern size_t cacheSize;
extern size_t cacheCount;

//Debug 
extern size_t cacheHits;
extern size_t cacheMisses;

// Need to hash the start, end, and hash from the request packet to get the answer (if it exists)
// If it exists, skip bruteforcing, else bruteforce the answer and add it to the cache.
int searchCache(RequestPacket clientRequest, uint64_t *answer);

// Take the start,end, and hash as the key, and the answer as the value.
// Need a unique hash function thats easy to check and computer.
int addToCache(RequestPacket clientRequest, uint64_t answer);


// Can resize the cache depending on the load factor threshold
void resizeCache(size_t updateCapacity);

void debugPrintHashStats();

// Utility function to clear the cache, might need if there is ALOT of requests and memory usage becomes a issue.
int clearCache();
// Simple utility function to check/skip the cache check if it's empty.
int isCacheEmpty();


#endif