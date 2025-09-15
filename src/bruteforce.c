#include <stdint.h>
#include <stdio.h>
#include <string.h>
// #include <openssl/sha.h> // for SHA256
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

    printf("Bruteforcing from %lu to %lu with priority %u...\n", start, end, prio);

    // Loop the range [start, end),
    //   compute the SHA-256 hash of each number
    //   and compare it with the target hash
    for (uint64_t i = start; i < end; i++)
    {

        // Buffer for computed hash
        uint8_t hash_i[SHA256_DIGEST_LENGTH];

        // SHA256(
        //      const unsigned char *d,     -> pointer to data to be hashed
        //      size_t n,                   -> size of data to be hashed
        //      unsigned char *md           -> output buffer for the hash
        // );
        SHA256((uint8_t *)&i, sizeof(i), hash_i);

        // Compare with target hash
        // memcmp returns 0 if the two memory areas are equal
        if (memcmp(hash, hash_i, SHA256_DIGEST_LENGTH) == 0)
        {
            printf("Found preimage: %lu\n", i);
            return i;
        }
    }

    printf("Preimage not found in the given range.\n");

    return -1;
}