#include "../include/handleRequest.h"
#include "../include/queue.h"
#include "../include/handleClient.h"
#include "../include/utils.h"

/**
 * @brief Handle a client request.
 *
 * @param   client_fd   The file descriptor of the connected client socket
 * @return  int         Status code indicating success or type of failure
 */
int handleRequest(int client_fd)
{
    // Read request from client
    uint8_t requestBuffer[PACKET_REQUEST_SIZE];
    ssize_t got = recv_n(client_fd, requestBuffer, PACKET_REQUEST_SIZE);

    // Incorrect number of bytes read
    if (got != PACKET_REQUEST_SIZE)
    {
        close(client_fd);
        return -1;
    }

    // Get priority for queue
    uint8_t priority = requestBuffer[PACKET_REQUEST_PRIO_OFFSET];

    // Create ClientRequestData to pass to the task
    ClientRequestData *requestData = malloc(sizeof(ClientRequestData));
    // Malloc failed
    if (requestData == NULL)
    {
        close(client_fd);
        return -2;
    }

    // Fill ClientRequestData file descriptor and buffer
    requestData->client_fd = client_fd;
    memcpy(requestData->requestBuff, requestBuffer, PACKET_REQUEST_SIZE);

    // Create ThreadTask for the client request
    ThreadTask task = {
        .type = CLIENT_TASK,
        .priority = priority,
        .execute = handleClientThreadTasks,
        .data = requestData,
        .resumable = 0};

    // Enqueue the task
    enqueueTask(task);

    return 0;
}