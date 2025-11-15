#include "../include/handleRequest.h"
#include "../include/queue_fifo.h"
#include "../include/handleClient.h"
#include "../include/utils.h"

/**
 * @brief   Worker thread task to read the request from the client (FIFO version)
 */
static void processClientConnection(void *data)
{
    ClientRequestData *requestData = (ClientRequestData *)data;
    int client_fd = requestData->client_fd;

    // Read request from client
    uint8_t requestBuffer[PACKET_REQUEST_SIZE];
    ssize_t got = recv_n(client_fd, requestBuffer, PACKET_REQUEST_SIZE);

    if (got != PACKET_REQUEST_SIZE)
    {
        close(client_fd);
        free(requestData);
        return;
    }

    // Get priority (stored but not used for ordering in FIFO)
    uint8_t priority = requestBuffer[PACKET_REQUEST_PRIO_OFFSET];

    // Fill the request buffer
    memcpy(requestData->requestBuff, requestBuffer, PACKET_REQUEST_SIZE);

    // Create task (priority stored but not used for ordering)
    // Use simple handleClientThreadTask (no chunking/dispatching)
    ThreadTask task = {
        .type = CLIENT_TASK,
        .priority = priority,
        .execute = handleClientThreadTask,
        .data = requestData,
        .resumable = 0};

    // Enqueue using FIFO queue
    enqueueTaskFIFO(task);
}

/**
 * @brief   Handle a new client connection (FIFO version)
 */
int handleRequest(int client_fd)
{
    ClientRequestData *requestData = malloc(sizeof(ClientRequestData));
    if (requestData == NULL)
    {
        close(client_fd);
        return -2;
    }

    requestData->client_fd = client_fd;

    // Create initial task to read request
    ThreadTask task = {
        .type = CLIENT_TASK,
        .priority = 0,
        .execute = processClientConnection,
        .data = requestData,
        .resumable = 0};

    // Enqueue using FIFO queue
    enqueueTaskFIFO(task);

    return 0;
}

