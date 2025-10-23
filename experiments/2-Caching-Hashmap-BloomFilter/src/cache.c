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

// Cache hash function
static int computeHash(const RequestPacket *clientRequest) {
    uint64_t h = 5381;
    for (int i = 0; i < PACKET_HASH_SIZE; ++i) {
        h = ((h << 5) + h) ^ clientRequest->hash_be[i];
    }
    return h;
}

// Compare two requests
static int requestEquals(const RequestPacket *a, const RequestPacket *b) {
    return a->start_be == b->start_be &&
           a->end_be == b->end_be &&
           memcmp(a->hash_be, b->hash_be, PACKET_HASH_SIZE) == 0;
}

// Search the cache
int searchCache(RequestPacket clientRequest, uint64_t *answer) {
    if (!cache || cacheSize == 0 || !bloomMaybeContains(clientRequest.hash_be)) {
        cacheMisses++;
        return 0;
    }

    uint64_t h = computeHash(&clientRequest);
    size_t index = h % cacheSize;

    for (size_t i = 0; i < cacheSize; ++i) {
        size_t probe = (index + i) % cacheSize;
        if (cache[probe].occupied && requestEquals(&cache[probe].clientRequest, &clientRequest)) {
            *answer = cache[probe].value;
            cacheHits++;
            return 1;
        }
    }

    cacheMisses++;
    return 0;
}

// Add to cache
int addToCache(RequestPacket clientRequest, uint64_t answer) {
    if (!cache || cacheSize == 0) {
        resizeCache(HASH_INIT_CAPACITY);
    }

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

// Resize cache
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
