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
int bruteforce_hash(uint64_t start, uint64_t end, const uint8_t target_hash[PACKET_HASH_SIZE], uint64_t *out_value){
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
 * @brief Dynamically splits a bruteforce request into easier/smaller "chunks" (ie smaller search ranges) and enqueues into the queue
 *
 * This function acts as a dispatcher: it divides the numeric range [current, end) into fixed-size chunks,
 * creates a new BruteForceData struct for each chunk, and enqueues a corresponding task into the thread pool.
 * Each chunk task will independently attempt to find a preimage that matches the target hash.
 * If any chunk finds the answer, all other tasks will exit early by checking the shared shutdown flag.
 *
 * @param data    A generic pointer with a BruteForceData struct containing the full search range and client metadata.
 *       
 * @return void
 */
 void bruteForceDispatcher(void* data) {
    BruteForceData* bd = (BruteForceData*)data;

    uint64_t total = bd->end - bd->current;
    uint64_t chunkSize = bd->chunkSize;
    uint64_t numOfChunks = (total + chunkSize - 1) / chunkSize;

    for (uint64_t i = 0; i < numOfChunks; i++) {
        if (atomic_load(&shutdown_requested) || bd->found) break; // Early exit if shutdown or answer found

        uint64_t chunkStart = bd->current + i * chunkSize;
        uint64_t chunkEnd = (chunkStart + chunkSize < bd->end) ? chunkStart + chunkSize : bd->end; // ensure that chunks cover the whole range [start, end)

        BruteForceData* chunkData = malloc(sizeof(BruteForceData));
        pthread_mutex_init(&chunkData->lock, NULL); // init the mutex to prevent threads from interfering once taken
        // Copy over all the request infomation, as well as, all the chunk information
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

        enqueueTask(chunkTask); //Put the new chunk into the queue
    }
    
    // Destory the lock on the BruteForceData struct and free it (since its now divided into chunks in the queue)
    pthread_mutex_destroy(&bd->lock); 
    free(bd);
}
/**
 * @brief Executes a bruteforce over a the [start,end) values for a given chunk.
 *
 * If the hash is matched within the chunk, the result is sent to the client, 
 * and the shared state is updated to signal completion for other chunks.
 *
 * @param bd    A generic pointer with a BruteForceData struct containing the chunk boundaries and shared job metadata.
 * @return void
**/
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
        printf("A thread has found the answer: answer=%llu \n",answer);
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
