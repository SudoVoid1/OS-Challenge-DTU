#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <inttypes.h>
#include "../messages.h"


// Returns 1 if found, 0 if not found
int bruteforce_hash(uint64_t start, uint64_t end, const uint8_t target_hash[PACKET_HASH_SIZE], uint64_t *out_value)
{
    for (uint64_t i = start; i < end; i++)
    {
        // The input to SHA-256 must be little-endian
        uint64_t attempt_LE = htole64(i);

        uint8_t attempt_Hash[PACKET_HASH_SIZE];
        SHA256((uint8_t *)&attempt_LE, sizeof(attempt_LE), attempt_Hash);

        if (memcmp(attempt_Hash, target_hash, PACKET_HASH_SIZE) == 0)
        {
            printf("Found preimage: %" PRIu64 "\n", i);

            // Return the value in host order via out_value
            *out_value = i;
            return 1; // found
        }
    }

    printf("Preimage not found in the given range.\n");
    return 0; // not found
}