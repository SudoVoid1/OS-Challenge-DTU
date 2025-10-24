#include "../include/cache.h"
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#define BLOOM_SIZE_BITS 1000000
#define BLOOM_HASH_COUNT 2

uint8_t bloom[BLOOM_SIZE_BITS / 8]; // 125 KB

CacheEntry *cache = NULL;
size_t cacheSize = 0;
size_t cacheCount = 0;

size_t cacheHits = 0;
size_t cacheMisses = 0;

// Bloom hash functions
static uint64_t bloomHash1(const uint8_t *data) {
    uint64_t h = 5381;
    for (int i = 0; i < PACKET_HASH_SIZE; ++i) {
        h = ((h << 5) + h) ^ data[i];
    }
    return h;
}

static uint64_t bloomHash2(const uint8_t *data) {
    uint64_t h = 0;
    for (int i = 0; i < PACKET_HASH_SIZE; ++i) {
        h = data[i] + (h << 6) + (h << 16) - h;
    }
    return h;
}

static void bloomInsert(const uint8_t *hash) {
    size_t i1 = bloomHash1(hash) % BLOOM_SIZE_BITS;
    size_t i2 = bloomHash2(hash) % BLOOM_SIZE_BITS;
    bloom[i1 / 8] |= (1 << (i1 % 8));
    bloom[i2 / 8] |= (1 << (i2 % 8));
}

static int bloomMaybeContains(const uint8_t *hash) {
    size_t i1 = bloomHash1(hash) % BLOOM_SIZE_BITS;
    size_t i2 = bloomHash2(hash) % BLOOM_SIZE_BITS;
    return (bloom[i1 / 8] & (1 << (i1 % 8))) &&
           (bloom[i2 / 8] & (1 << (i2 % 8)));
}

/**
 * @brief   Computes a hash for the clients request using the DJB2-XOR algorithm
 *
 * @param   RequestPacket       A pointer to a struct holding the clients request
 * @return  int                 The computed hash for the cache
 
 */
static int computeHash(const RequestPacket *clientRequest) {
    uint64_t h = 5381;
    for (int i = 0; i < PACKET_HASH_SIZE; ++i) {
        h = ((h << 5) + h) ^ clientRequest->hash_be[i];
    }
    return h;
}

/**
 * @brief   A simple utility function to compare RequestPacket structs
 *
 * @param   a          A pointer to a RequestPacket struct
 * @param   b          A pointer to a RequestPacket struct
 * @return  int       
 * @retval  1          The two RequestPackets ARE equal
 * @retval  0          The two RequestPackets AREN'T equal
 */
static int requestEquals(const RequestPacket *a, const RequestPacket *b) {
    return a->start_be == b->start_be &&
           a->end_be == b->end_be &&
           memcmp(a->hash_be, b->hash_be, PACKET_HASH_SIZE) == 0;
}

/**
 * @brief   A function to search the cache for a given request to see if it was already bruteforced
 *
 * @param   clientRequest       The RequestPacket sent by the client
 * @param   answer              A pointer to hold the answer to the request (if found)
 * @return  int                 Status of the search.
 * @retval  1                   Request WAS found in the cache, storing the bruteforced answer.
 * @retval  0                   Request WASN'T found in the cache
 */
int searchCache(RequestPacket clientRequest, uint64_t *answer) {
    // Quick exit for unsen hashs/invade cache
    if (!cache || cacheSize == 0 || !bloomMaybeContains(clientRequest.hash_be)) {
        cacheMisses++;
        return 0;
    }
    // Computes the index for the hash we're looking for
    uint64_t h = computeHash(&clientRequest);
    size_t index = h % cacheSize;

    // Probes the index we found until it finds the matching request (and answer)
    for (size_t i = 0; i < cacheSize; ++i) {
        size_t probe = (index + i) % cacheSize;
        // If the space is filled and the requestPackets are the same
        if (cache[probe].occupied && requestEquals(&cache[probe].clientRequest, &clientRequest)) {
            // Populate the returned answer with the value from the cache
            *answer = cache[probe].value;
            cacheHits++;
            return 1;
        }
    }
    // If not found (even with the index) return 0 to recompute the answer
    cacheMisses++;
    return 0;
}

/**
 * @brief   Adds a RequestPacket and its answer to the cache to be used for fast lookup later
 *
 * @param   clientRequest       The RequestPacket sent by the client
 * @param   answer              The answer to the requst after bruteforcing it.
 * @return  int                 Status of adding to cache.
 * @retval  1                   Successfully added the value to the cache
 * @retval  0                   Unable to add the value to the cachee
 */
int addToCache(RequestPacket clientRequest, uint64_t answer) {
    // Init for the cache
    if (!cache || cacheSize == 0) {
        resizeCache(HASH_INIT_CAPACITY);
    }

    // If we surpase the load factor we need to resize the cache to accomodate new entries
    if ((double)cacheCount / cacheSize >= LOAD_FACTOR_THRESHOLD) {
        resizeCache(2 * cacheSize);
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
            bloomInsert(clientRequest.hash_be);
            return 1;
        }
    }

    return 0;
}

/**
 * @brief   Ultility function to dynamically add more memory to the cache if the load factor gets to high
 *
 * @param   updateCapacity      The new capacity for the cache
 * @return  void                Free's the memory of the old cache and returns
 */
void resizeCache(size_t updateCapacity) {
    CacheEntry *oldCache = cache;
    size_t oldSize = cacheSize;

    cache = calloc(updateCapacity, sizeof(CacheEntry));
    if (!cache) {
        fprintf(stderr, "Failed to allocate resized cache.\n");
        exit(EXIT_FAILURE);
    }

    cacheSize = updateCapacity;
    cacheCount = 0;
    memset(bloom, 0, sizeof(bloom)); // reset bloom filter

    // Reinsert old entries into the new/bigger cache
    for (size_t i = 0; i < oldSize; ++i) {
        if (oldCache[i].occupied) {
            addToCache(oldCache[i].clientRequest, oldCache[i].value);
        }
    }

    free(oldCache);
}

int isCacheEmpty() {
    return cacheCount == 0;
}

int clearCache() {
    if (cache != NULL) {
        free(cache);
        cache = NULL;
        cacheSize = 0;
        cacheCount = 0;
        memset(bloom, 0, sizeof(bloom));
        return 1;
    }
    return 0;
}

void debugPrintFullHashtable() {
    for (size_t i = 0; i < cacheSize; ++i) {
        if (cache[i].occupied) {
            printf("  [%zu] start: %llu, end: %llu, hash: ", i,
                   cache[i].clientRequest.start_be,
                   cache[i].clientRequest.end_be);
            for (int j = 0; j < PACKET_HASH_SIZE; ++j) {
                printf("%02x", cache[i].clientRequest.hash_be[j]);
            }
            printf(", value: %llu\n", cache[i].value);
        } else {
            printf("  [%zu] EMPTY\n", i);
        }
    }
}

void debugPrintHashStats() {
    printf("Cache Size: %zu\n", cacheSize);
    printf("Cache Count: %zu\n", cacheCount);
    printf("Load Factor: %.2f\n", (double)cacheCount / cacheSize);

    size_t total = cacheHits + cacheMisses;
    double hitRate = total ? ((double)cacheHits / total) * 100.0 : 0.0;

    printf("Cache Stats:\n");
    printf("  Hits:    %zu\n", cacheHits);
    printf("  Misses:  %zu\n", cacheMisses);
    printf("  HitRate: %.2f%%\n", hitRate);
}
