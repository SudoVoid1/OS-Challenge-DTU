#ifndef BRUTEFORCE_H
#define BRUTEFORCE_H

#include <stdint.h>
int bruteforce_hash(uint64_t start, uint64_t end, const uint8_t target_hash[32], uint64_t *out_value);

#endif
