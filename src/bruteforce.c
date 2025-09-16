#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <inttypes.h>
#include <arpa/inet.h> // for be64toh, htole64, etc.
#include "../messages.h"

uint64_t bruteforce(
    // All bytes are in network order (big-endian) upon arrival
    const uint8_t *hash_be, // pointer to the target hash (byte array of length HASH_SIZE)
    uint64_t start_be,      // start of the search range (inclusive)
    uint64_t end_be,        // end of the search range (exclusive)
    uint8_t prio_be)        // priority level for the brute-force operation (0-10)
{
    // Convert network byte order (big-endian) range to host byte order
    uint64_t start_ho = be64toh(start_be);
    uint64_t end_ho = be64toh(end_be);

    printf("##### BRUTEFORCE.c #####\n");
    printf("Received request to bruteforce hash: ");
    for (int i = 0; i < PACKET_HASH_SIZE; i++)
    {
        printf("%02x", hash_be[i]);
    }
    printf("\n");
    printf("Bruteforcing from %" PRIu64 " to %" PRIu64 " with priority %u...\n", start_ho, end_ho, prio_be);

    for (uint64_t i_ho = start_ho; i_ho < end_ho; i_ho++)
    {
        // According to the assignment, the input to the hash function must be little-endian
        uint64_t i_le = htole64(i_ho);

        // Buffer to store the computed hash
        uint8_t hash_i[PACKET_HASH_SIZE];

        // Compute SHA-256 hash of the little-endian number
        SHA256((uint8_t *)&i_le, sizeof(i_le), hash_i);

        // Compare the computed hash (big-endian) with the target hash (also big-endian)
        if (memcmp(hash_be, hash_i, PACKET_HASH_SIZE) == 0)
        {

            printf("Found preimage: %lu\n, because SHA-256(%lu) == %02x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x\n", i_ho, i_ho,
                   hash_i[0], hash_i[1], hash_i[2], hash_i[3], hash_i[4], hash_i[5], hash_i[6], hash_i[7],
                   hash_i[8], hash_i[9], hash_i[10], hash_i[11], hash_i[12], hash_i[13], hash_i[14], hash_i[15]);

            // The return value (the found preimage) must be in network byte order
            return htobe64(i_ho);
        }
    }

    printf("Preimage not found in the given range.\n");
    return (uint64_t)-1; // No need to convert -1 as it's a special value
}