#ifndef BRUTEFORCE_H
#define BRUTEFORCE_H

#include "common.h"
#include "requestPacket.h"

int bruteforceHash(uint64_t start, uint64_t end, const uint8_t target_hash[PACKET_HASH_SIZE], uint64_t *out_value);

#endif
