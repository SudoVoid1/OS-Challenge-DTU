#include "../include/messages.h"
#include "../include/bruteforce.h"
#include "../include/signals.h"
#include "../include/utils.h"
#include "../include/queue_fifo.h"

// Thread-local SHA256 context to avoid contention
__thread SHA256_CTX g_thread_ctx;

// Define a manageable batch size
// TODO: Tune this value based on some tests
#define MAX_CHUNKS_PER_DISPATCH 1000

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

        // --- FIX VINCENT: ---
        // Use the three-step API instead of SHA256()
        SHA256_Init(&g_thread_ctx);
        SHA256_Update(&g_thread_ctx, (uint8_t *)&attempt_LE, sizeof(attempt_LE));
        SHA256_Final(attempt_hash, &g_thread_ctx);

        // Compare the computed hash with the target hash
        if (memcmp(attempt_hash, target_hash, PACKET_HASH_SIZE) == 0)
        {
            *out_value = i;
            return 1;
        }
    }

    return 0; // not found
}

/**
 * @brief   REFACTORED: Splits a bruteforce request into chunks and enqueues them *in batches*.
 *
 * FIX VINCENT:
 * This function no longer loops through ALL chunks. It dispatches ONE
 * manageable BATCH of chunks (MAX_CHUNKS_PER_DISPATCH) and then re-enqueues
 * itself to handle the next batch. This prevents it from
 * monopolizing a worker thread and flooding the queue.
 *
 * @param   void* data      A generic pointer to a BruteForceData struct.
 * @return  void
 */

void bruteForceDispatcher(void *data)
{
    // Pointer to search range BruteForceData struct
    BruteForceData *dispatcherData = (BruteForceData *)data;
    BruteForceRequest *req = dispatcherData->request;

    // --- FIX VINCENT: REFACTORED BATCHING LOGIC ---

    // Check for shutdown or if answer was found by another task
    if (atomic_load(&shutdown_requested) || atomic_load(&req->found))
    {
        free(dispatcherData); // This dispatch job is cancelled
        return;
    }

    // Get range for this *entire* dispatch job
    uint64_t current = dispatcherData->current;
    uint64_t end = dispatcherData->end;
    uint64_t chunkSize = dispatcherData->chunkSize;

    // Calculate how many chunks to dispatch in *this* batch
    uint64_t remaining_work = end - current;
    uint64_t total_chunks_needed = (remaining_work + chunkSize - 1) / chunkSize;
    uint64_t chunks_to_dispatch = (total_chunks_needed < MAX_CHUNKS_PER_DISPATCH)
                                      ? total_chunks_needed
                                      : MAX_CHUNKS_PER_DISPATCH;
    
    // Set total chunks on first dispatch (when current == start)
    if (current == req->start && atomic_load(&req->total_chunks) == 0)
    {
        uint64_t total_work = req->end - req->start;
        uint64_t total_chunks = (total_work + chunkSize - 1) / chunkSize;
        atomic_store(&req->total_chunks, (int)total_chunks);
    }

    // --- Dispatch one batch ---
    for (uint64_t i = 0; i < chunks_to_dispatch; i++)
    {
        // Stop dispatching if answer is found mid-batch
        if (atomic_load(&req->found))
            break;

        uint64_t chunkStart = current + i * chunkSize;
        uint64_t chunkEnd = (chunkStart + chunkSize < end)
                                ? chunkStart + chunkSize
                                : end;

        // Create the actual chunk data
        BruteForceData *chunk = malloc(sizeof(BruteForceData));
        if (!chunk)
            continue; // Malloc failed, skip this chunk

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
        enqueueTaskFIFO(task);
    }

    // --- Check if more work remains ---
    uint64_t next_start = current + chunks_to_dispatch * chunkSize;

    if (next_start < end && !atomic_load(&shutdown_requested) && !atomic_load(&req->found))
    {
        // More work to do.
        // -> Re-enqueue this dispatcher for the next batch.

        // Update the starting point for the *next* batch
        dispatcherData->current = next_start;

        ThreadTask next_dispatcher_task = {
            .type = BRUTEFORCE_TASK,
            .priority = req->priority,       // Keep same priority
            .execute = bruteForceDispatcher, // Points to this same function
            .data = dispatcherData,          // Pass the *updated* data
            .resumable = 0                   // Dispatcher itself isn't resumable
        };
        enqueueTaskFIFO(next_dispatcher_task);
    }
    else
    {
        // This dispatcher's job is complete (or cancelled), free its data
        free(dispatcherData);
    }
}

/**
 * @brief Executes a bruteforce over a the [start,end) values for a given chunk.
 *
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
    else
    {
        // Chunk completed without finding answer
        // Increment completed chunks counter
        int completed = atomic_fetch_add(&req->chunks_completed, 1) + 1;
        int total = atomic_load(&req->total_chunks);
        
        // If all chunks are done and no answer was found, send 0 and close
        if (total > 0 && completed >= total && !atomic_load(&req->found))
        {
            pthread_mutex_lock(&req->lock);
            
            // Double-check: another thread might have found it or closed already
            if (!atomic_load(&req->found) && req->active)
            {
                // Send answer = 0 (not found)
                uint64_t answer_be = htobe64(0);
                send_n(req->client_fd, &answer_be, PACKET_RESPONSE_SIZE);
                
                // Close the client connection
                close(req->client_fd);
                req->active = 0;
            }
            
            pthread_mutex_unlock(&req->lock);
        }
    }

    // Free the chunk brute force data
    free(bd);
}

