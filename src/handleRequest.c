#include "../include/handleRequest.h"
#include "../include/queue.h"
#include "../include/handleClient.h"
#include "../include/utils.h"

/**
 * @brief   A new worker thread task to read the request from the client.
 *
 * This function is executed by a worker thread. It performs the blocking
 * recv_n call, which was previously blocking the main thread in handleRequest.
 * After successfully reading, it enqueues the *actual* processing task.
 *
 * @param   data    A pointer to ClientRequestData containing the client_fd.
 */
static void processClientConnection(void *data)
{
    ClientRequestData *requestData = (ClientRequestData *)data;
    int client_fd = requestData->client_fd;

    // --- FIX VINCENT: MOVED BLOCKING CALL ---
    // Read request from client (this blocks, but now on a worker thread)
    uint8_t requestBuffer[PACKET_REQUEST_SIZE];
    ssize_t got = recv_n(client_fd, requestBuffer, PACKET_REQUEST_SIZE);
    // ---------------------------

    // Incorrect number of bytes read
    if (got != PACKET_REQUEST_SIZE)
    {
        close(client_fd);
        free(requestData); // Free the data allocated in handleRequest
        return;
    }

    // Get priority for queue
    uint8_t priority = requestBuffer[PACKET_REQUEST_PRIO_OFFSET];

    // Fill the rest of the ClientRequestData struct
    memcpy(requestData->requestBuff, requestBuffer, PACKET_REQUEST_SIZE);

    // Create the *next* ThreadTask for the actual client request processing
    // (This is the task that was *originally* enqueued by handleRequest)
    ThreadTask task = {
        .type = CLIENT_TASK,
        .priority = priority,
        .execute = handleClientThreadTasks, // The function from handleClient.c
        .data = requestData,                // Pass the *same* data struct, now filled
        .resumable = 0};

    // Enqueue the task
    enqueueTask(task);
}

/**
 * @brief   Handle a new client connection (non-blocking).
 *
 * This function is called by the main thread. It no longer reads the request.
 * It just allocates space for the request and enqueues the *first*
 * task (processClientConnection) to read the data off the main thread.
 *
 * @param   client_fd   The file descriptor of the connected client socket
 * @return  int         Status code indicating success or type of failure
 */
int handleRequest(int client_fd)
{
    // Create ClientRequestData to pass to the task
    ClientRequestData *requestData = malloc(sizeof(ClientRequestData));
    // Malloc failed
    if (requestData == NULL)
    {
        close(client_fd);
        return -2;
    }

    // --- FIX VINCENT ---
    // We only store the client_fd.
    // The buffer will be filled by the worker thread.
    requestData->client_fd = client_fd;

    // Create the *initial* ThreadTask to read the request
    ThreadTask task = {
        .type = CLIENT_TASK,
        .priority = 0,                      // Give it a neutral priority; will be updated
        .execute = processClientConnection, // The new function to handle blocking I/O
        .data = requestData,
        .resumable = 0};
    // ----------------

    // Enqueue the task
    enqueueTask(task);

    return 0; // Returns immediately to the main thread
}