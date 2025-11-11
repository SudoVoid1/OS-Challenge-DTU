#include "../include/messages.h"
#include "../include/bruteforce.h"
#include "../include/signals.h"
#include "../include/utils.h"
#include "../include/queue.h"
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
    // Loop from start to end (not inclusive)
    for (uint64_t i = start; i < end; i++)
    {
        // The input to SHA-256 must be little-endian
        uint64_t attempt_LE = htole64(i);

        // Compute the SHA-256 hash of the current attempt
        uint8_t attempt_hash[PACKET_HASH_SIZE];
        SHA256((uint8_t *)&attempt_LE, sizeof(attempt_LE), attempt_hash);

        // Compare the computed hash with the target hash
        //      -> attempt hash is a byte array, so no endianness conversion needed
        //      -> target_hash is also a byte array, so no endianness conversion needed
        //      -> we can just compare the byte arrays directly

        // memcmp returns 0 if the memory blocks are equal
        if (memcmp(attempt_hash, target_hash, PACKET_HASH_SIZE) == 0)
        {
            // debug
            // printf("Found preimage: %" PRIu64 "\n", i);

            // Return the value IN HOST ORDER via out_value
            *out_value = i;

            // Return success
            return 1;
        }
    }

    //printf("Preimage not found in the given range.\n");
    return 0; // not found
}

/**
 * @brief Coordinates a brute-force search across a numeric range to find a preimage matching a target hash.
 *
 * This function runs in a dedicated thread and repeatedly claims chunks of the search space from a shared
 * BruteForceData structure. It checks for shutdown signals, task completion, and range exhaustion before
 * attempting each chunk. If a matching preimage is found, it sends the result to the client, cleans up
 * resources, and exits.
 *
 * @param data Pointer to a BruteForceData struct containing the search parameters, client socket, and shared state.
 * @return void
 */
 void bruteForceDispatcher(void* data) {
    BruteForceData* bd = (BruteForceData*)data;

    uint64_t total = bd->end - bd->current;
    uint64_t chunkSize = bd->chunkSize;
    uint64_t numOfChunks = (total + chunkSize - 1) / chunkSize;

    for (uint64_t i = 0; i < numOfChunks; i++) {
        if (atomic_load(&shutdown_requested) || bd->found) break;

        uint64_t chunkStart = bd->current + i * chunkSize;
        uint64_t chunkEnd = (chunkStart + chunkSize < bd->end) ? chunkStart + chunkSize : bd->end;

        BruteForceData* chunkData = malloc(sizeof(BruteForceData));
        pthread_mutex_init(&chunkData->lock, NULL);
        memcpy(chunkData->hash, bd->hash, SHA256_DIGEST_LENGTH);
        chunkData->current = chunkStart;
        chunkData->end = chunkEnd;
        chunkData->chunkSize = chunkSize;
        chunkData->answer = 0;
        chunkData->found = 0;
        chunkData->active = 1;
        chunkData->client_fd = bd->client_fd;

        ThreadTask chunkTask = {
            .type = BRUTEFORCE_TASK,
            .priority = bd->priority,
            .execute = helpBruteForce,
            .data = chunkData,
            .resumable = 1
        };

        enqueueTask(chunkTask);
    }

    pthread_mutex_destroy(&bd->lock);
    free(bd);
}

void helpBruteForce(void* data) {
    BruteForceData* bd = (BruteForceData*) data;
    if (atomic_load(&shutdown_requested)) {
        printf("Helper thread=%lu exiting due to shutdown\n", (unsigned long)pthread_self());
        return;
    }
    
    pthread_mutex_lock(&bd->lock);
    if (atomic_load(&shutdown_requested) || bd->found || bd->current >= bd->end || !bd->active) {
        pthread_mutex_unlock(&bd->lock);
        return;
    }

    uint64_t start = bd->current;
    uint64_t chunk = bd->chunkSize;
    bd->current += chunk;
    pthread_mutex_unlock(&bd->lock);

    uint64_t answer = 0;
    int found = bruteforce_hash(start, start + chunk, bd->hash, &answer);

    if (found) {
        printf("Coordinator found answer: fd=%d answer=%llu \n",bd->client_fd, answer);
        pthread_mutex_lock(&bd->lock);
        bd->answer = answer;
        bd->found = 1;
        bd->active = 0;

        uint64_t answer_be = htobe64(answer);
        send_n(bd->client_fd, &answer_be, PACKET_RESPONSE_SIZE);
        close(bd->client_fd);

        pthread_mutex_unlock(&bd->lock);
        pthread_mutex_destroy(&bd->lock);
        free(bd);
    }
}
