#ifndef BRUTEFORCE_H
#define BRUTEFORCE_H

#include "handleRequest.h"
#include "common.h"
int bruteforce_hash(uint64_t start, uint64_t end, const uint8_t target_hash[32], uint64_t *out_value);
void bruteForceCoordinator(void* data);
void helpBruteForce(BruteForceData* bd);
#endif
