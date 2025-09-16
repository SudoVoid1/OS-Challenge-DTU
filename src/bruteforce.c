#include <stdint.h>
#include <stdio.h>
#include <string.h>
// #include <openssl/sha.h> // for SHA256
#include <inttypes.h>
#include "../messages.h"

uint64_t bruteforce(
    const uint8_t *hash, // pointer to the target hash (byte array of length HASH_SIZE)
    uint64_t start,      // start of the search range (inclusive)
    uint64_t end,        // end of the search range (exclusive)
    uint8_t prio)        // priority level for the brute-force operation (0-10)
{

    /* *****
    BRUTEFORCE
    ***** */

    // Call the bruteforce function from bruteforce.c
    // to find the preimage in the specified range

    // Returns
    // - the found preimage (uint64_t)
    // - (-1) if not found

    printf("##### BRUTEFORCE.c #####\n");

    printf("Received request to bruteforce hash: ");
    for (int i = 0; i < 32; i++)
    {
        printf("%02x", hash[i]);
    }
    printf("\n");

    printf("Bruteforcing from %" PRIu64 " to %" PRIu64 " with priority %u...\n", start, end, prio);

    // Loop the range [start, end),
    //   compute the SHA-256 hash of each number
    //   and compare it with the target hash
    for (uint64_t i = start; i < end; i++)
    {
        // Buffer (endianness: little-endian) to store the computed hash
        uint8_t hash_i[SHA256_DIGEST_LENGTH];
        // Convert i to little-endian
        uint64_t i_le = htole64(i);
        // Compute SHA-256 hash of i_le
        SHA256((uint8_t *)&i_le, sizeof(i_le), hash_i);
        // Compare the computed hash (big-endian) with the target hash (big-endian!)
        if (memcmp(hash, hash_i, SHA256_DIGEST_LENGTH) == 0)
        {
            printf("Found preimage: %lu\n, because SHA-256(%lu) == %s\n", i, i, hash);
            return i;
        }
    }

    printf("Preimage not found in the given range.\n");

    return -1;
}