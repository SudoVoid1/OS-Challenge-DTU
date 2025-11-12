#include "../include/messages.h"
#include "../include/bruteforce.h"
#include "../include/signals.h"
#include "../include/utils.h"
#include "../include/queue.h"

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

    return 0; // not found
}

/**
 * @brief Splits a bruteforce request from the client into chunks and enqueues each chunk as a separate task.
 *
 * This function serves as a dispatcher for a bruteforce chunks/tasks. It divides [start, end)
 * into smaller chunks by creating new BruteForceData struct for each chunk. Each chunk task is
 * enqueued into the thread pool to be run by the next available thread.
 *
 * All chunk tasks share a pointer to the original BruteForceRequest, which contains the hash,
 * client metadata, and shared coordination flags. If any chunk finds the answer, the shared 'found' flag is
 * set, and all other tasks will exit early by checking this flag.
 *
 * @param void* data      A generic pointer to a BruteForceData struct used only for dispatching. Contains the full search range,
 *             chunk size, and a reference to the shared BruteForceRequest.
 *
 * @return void
 */

void bruteForceDispatcher(void *data)
{
    // Pointer to full search range BruteForceData struct
    BruteForceData *dispatcherData = (BruteForceData *)data;

    // Get the shared request pointer
    BruteForceRequest *req = dispatcherData->request;

    // Calculate number of chunks needed
    uint64_t total = dispatcherData->end - dispatcherData->current;
    uint64_t chunkSize = dispatcherData->chunkSize;
    uint64_t numChunks = (total + chunkSize - 1) / chunkSize;

    // Creating new requests with smaller chunks
    for (uint64_t i = 0; i < numChunks; i++)
    {

        // If shutdown is requested or answer already found, stop dispatching
        if (atomic_load(&shutdown_requested) || atomic_load(&req->found))
            break;

        uint64_t chunkStart = dispatcherData->current + i * chunkSize;
        uint64_t chunkEnd = (chunkStart + chunkSize < dispatcherData->end)
                                ? chunkStart + chunkSize
                                : dispatcherData->end;

        // Create the actual chunk data
        BruteForceData *chunk = malloc(sizeof(BruteForceData));
        chunk->current = chunkStart;
        chunk->end = chunkEnd;
        chunk->chunkSize = chunkSize;
        chunk->request = req;

        // Enqueue the chunk as a new task
        ThreadTask task = {
            .type = BRUTEFORCE_TASK,
            .priority = req->priority,
            .execute = helpBruteForce,
            .data = chunk,
            .resumable = 1};
        enqueueTask(task);
    }

    // Dispatcher data is no longer needed
    free(dispatcherData);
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
void helpBruteForce(void *data)
{
    // Cast the generic pointer to BruteForceData
    BruteForceData *bd = (BruteForceData *)data;
    // Get the shared request pointer
    BruteForceRequest *req = bd->request;

    if (atomic_load(&shutdown_requested) || atomic_load(&req->found) || !req->active)
    {
        free(bd);
        return;
    }

    uint64_t answer = 0;
    int found = bruteforce_hash(bd->current, bd->end, req->hash, &answer);

    if (found)
    {
        // Lock the request to safely update shared state
        pthread_mutex_lock(&req->lock);

        // Double-check if another chunk has already found the answer
        if (!atomic_load(&req->found))
        {
            // Update shared state
            req->answer = answer;
            atomic_store(&req->found, 1);
            req->active = 0;

            // Send the answer to the client
            uint64_t answer_be = htobe64(answer);
            send_n(req->client_fd, &answer_be, PACKET_RESPONSE_SIZE);

            // Close the client connection
            close(req->client_fd);
        }

        // Unlock the request
        pthread_mutex_unlock(&req->lock);
    }

    // Free the chunk brute force data
    free(bd);
}
