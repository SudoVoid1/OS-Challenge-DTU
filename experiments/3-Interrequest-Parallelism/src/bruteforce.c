#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <inttypes.h>
#include "../include/messages.h"

// 1. Include the modern EVP header
#include <openssl/evp.h>

/**
 * @brief   Brute-force search using the modern OpenSSL 3.0+ EVP API.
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
    // --- Modern OpenSSL 3.0+ (EVP) API ---
    // This is thread-safe, non-deprecated, and fast.

    // 2. Create a digest context. This object will be reused.
    //    EVP_MD_CTX_new() allocates it on the heap.
    EVP_MD_CTX *md_ctx = EVP_MD_CTX_new();
    if (md_ctx == NULL)
    {
        perror("EVP_MD_CTX_new failed");
        return 0; // Not found (due to error)
    }

    // Loop from start to end (not inclusive)
    for (uint64_t i = start; i < end; i++)
    {
        // The input to SHA-256 must be little-endian
        uint64_t attempt_LE = htole64(i);

        // Compute the SHA-256 hash of the current attempt
        uint8_t attempt_hash[PACKET_HASH_SIZE];
        unsigned int digest_len; // To store the actual length

        // 3. Initialize/Re-initialize the context for SHA256.
        //    This is the modern equivalent of SHA256_Init().
        if (EVP_DigestInit_ex(md_ctx, EVP_sha256(), NULL) != 1)
        {
            perror("EVP_DigestInit_ex failed");
            break; // Stop the loop on error
        }

        // 4. Update with the data.
        //    This is the modern equivalent of SHA256_Update().
        if (EVP_DigestUpdate(md_ctx, (uint8_t *)&attempt_LE, sizeof(attempt_LE)) != 1)
        {
            perror("EVP_DigestUpdate failed");
            break;
        }

        // 5. Finalize and get the hash.
        //    This is the modern equivalent of SHA256_Final().
        if (EVP_DigestFinal_ex(md_ctx, attempt_hash, &digest_len) != 1)
        {
            perror("EVP_DigestFinal_ex failed");
            break;
        }

        // --- End of OpenSSL part ---

        // Compare the computed hash with the target hash
        if (memcmp(attempt_hash, target_hash, PACKET_HASH_SIZE) == 0)
        {
            // Found it!
            *out_value = i;

            // 6. Clean up the context before returning
            EVP_MD_CTX_free(md_ctx);
            return 1;
        }
    }

    // 6. Clean up the context if we exit the loop (not found)
    EVP_MD_CTX_free(md_ctx);

    printf("Preimage not found in the given range.\n");
    return 0; // not found
}