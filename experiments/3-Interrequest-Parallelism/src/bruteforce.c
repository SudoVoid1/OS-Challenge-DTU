#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <inttypes.h>
#include <openssl/sha.h>
#include "../include/messages.h"

// Thread-local SHA256 context to avoid contention
__thread SHA256_CTX g_thread_ctx;

/**
 * @brief   Brute-force search for a preimage that hashes to the target hash.
 *
 * @param   start               The starting value (inclusive) for the search.
 * @param   end                 The ending value (exclusive) for the search.
 * @param   target_hash         The target hash to match (byte array, so no endianness).
 * @param   out_value           Pointer to store the found preimage (in host byte order).
 * @return  int                 Status of the search.
 * @retval  1                   Found a matching preimage, stored in out_value.
 * @retval  0                   No matching preimage found in the given range.
 */
int bruteforce_hash(uint64_t start, uint64_t end, const uint8_t target_hash[PACKET_HASH_SIZE], uint64_t *out_value)
{
    uint8_t attempt_hash[PACKET_HASH_SIZE];

    // Loop from start to end (not inclusive)
    for (uint64_t i = start; i < end; i++)
    {
        // The input to SHA-256 must be little-endian
        uint64_t attempt_LE = htole64(i);

        // Use the three-step API instead of SHA256()
        SHA256_Init(&g_thread_ctx);
        SHA256_Update(&g_thread_ctx, (uint8_t *)&attempt_LE, sizeof(attempt_LE));
        SHA256_Final(attempt_hash, &g_thread_ctx);

        // Compare the computed hash with the target hash
        if (memcmp(attempt_hash, target_hash, PACKET_HASH_SIZE) == 0)
        {
            // Return the value IN HOST ORDER via out_value
            *out_value = i;
            // Return success
            return 1;
        }
    }

    printf("Preimage not found in the given range.\n");
    return 0; // not found
}