#include "../include/cache.h"
#include <stdint.h>
#include <string.h>

CacheEntry *cache = NULL;
size_t cacheSize = 0;
size_t cacheCount = 0;

size_t cacheHits = 0;
size_t cacheMisses = 0;


// Hash function that combines the start, end, and target hash from the clientRequest.
static int computeHash(const RequestPacket *clientRequest ){
    uint64_t h = clientRequest->start_be ^ clientRequest->end_be;
    for (int i = 0; i < PACKET_HASH_SIZE; ++i) {
        h = h * 31 + clientRequest->hash_be[i]; 
    }
    return h;
}

// Just a helper function to compare the contents of two RequestPackets.
static int requestEquals(const RequestPacket *a, const RequestPacket *b) {
    return a->start_be == b->start_be &&
           a->end_be == b->end_be &&
           memcmp(a->hash_be, b->hash_be, PACKET_HASH_SIZE) == 0;
}

int searchCache(RequestPacket clientRequest, uint64_t *answer){
    if (!cache || cacheSize == 0) {
        cacheMisses++;
        return 0;
    }

    uint64_t h = computeHash(&clientRequest);
    size_t index = h % cacheSize;

    for (size_t i = 0; i < cacheSize; ++i) {
        size_t probe = (index + i) % cacheSize;
        // If the space is filled and the requestPackets are the same
        if (cache[probe].occupied && requestEquals(&cache[probe].clientRequest, &clientRequest)) {
            *answer = cache[probe].value;
            cacheHits++;
            return 1;
        }
    }
    // If the request hasn't been seen yet, we return 0 to signal that we need to bruteforce
    cacheMisses++;
    return 0;
}
int addToCache(RequestPacket clientRequest, uint64_t answer){
    // Init for the cache
    if (!cache || cacheSize == 0) {
        resizeCache(HASH_INIT_CAPACITY);
    }
    // If we surpase the load factor we need to resize the cache to accomodate new entries
    if ((double)cacheCount / cacheSize >= LOAD_FACTOR_THRESHOLD){
        resizeCache(2 * cacheSize );
    }

    uint64_t h = computeHash(&clientRequest);
    size_t index = h % cacheSize;

    for (size_t i = 0; i < cacheSize; ++i) {
        size_t probe = (index + i) % cacheSize;
        if (!cache[probe].occupied) {
            cache[probe].clientRequest = clientRequest;
            cache[probe].value = answer;
            cache[probe].occupied = 1;
            cacheCount++;
            return 1;
        }
    }
    return 0;
}

void resizeCache(size_t updateCapacity) {
    // Save old cache
    CacheEntry *oldCache = cache;
    size_t oldSize = cacheSize;

    // Allocate new cache
    cache = calloc(updateCapacity, sizeof(CacheEntry));
    if (!cache) {
        fprintf(stderr, "Failed to allocate resized cache.\n");
        exit(EXIT_FAILURE);
    }

    cacheSize = updateCapacity;
    cacheCount = 0;

    // Reinsert old entries
    for (size_t i = 0; i < oldSize; ++i) {
        if (oldCache[i].occupied) {
            addToCache(oldCache[i].clientRequest, oldCache[i].value);
        }
    }

    // Free old cache
    free(oldCache);
}

int isCacheEmpty(){
    return cacheCount == 0;
}

int clearCache() {
    if (cache != NULL) {
        free(cache);
        cache = NULL;
        cacheSize = 0;
        cacheCount = 0;
        return 1;
    }
    return 0;
}

void debugPrintFullHashtable(){
    for (size_t i = 0; i < cacheSize; ++i) {
        if (cache[i].occupied) {
            printf("  [%zu] start: %llu, end: %llu, hash: ", i, cache[i].clientRequest.start_be, cache[i].clientRequest.end_be);
            for (int j = 0; j < PACKET_HASH_SIZE; ++j) {
                printf("%02x", cache[i].clientRequest.hash_be[j]);
            }
            printf(", value: %llu\n", cache[i].value);
        } else {
            printf("  [%zu] EMPTY\n", i);
        }
    }
}

void debugPrintHashStats(){
    printf("Cache Size: %zu\n", cacheSize);
    printf("Cache Count: %zu\n", cacheCount);
    printf("Load Factor: %.2f\n", (double)cacheCount / cacheSize);

    size_t total = cacheHits + cacheMisses;
    double hitRate = total ? ((double)cacheHits / total) * 100.0 : 0.0;

    printf("Cache Stats:\n");
    printf("  Hits:    %zu\n", cacheHits);
    printf("  Misses:  %zu\n", cacheMisses);
    printf("  HitRate: %.2f%%\n", hitRate);
    // Full debug to see contents of the cache/hash table
    //debugPrintFullHashtable();
}

