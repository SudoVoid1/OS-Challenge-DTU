#include "../include/handleRequest.h"
#include "../include/queue.h"
#include "../include/handleClient.h"
#include "../include/utils.h"

int handleRequest(int client_fd){
    // Read request from client
    uint8_t requestBuffer[PACKET_REQUEST_SIZE];
    ssize_t got = recv_n(client_fd, requestBuffer, PACKET_REQUEST_SIZE);
    if(got != PACKET_REQUEST_SIZE){
        close(client_fd);
        return -1;
    }
    // Get priority for queue
    uint8_t priority = requestBuffer[PACKET_REQUEST_PRIO_OFFSET];

    ClientRequestData* requestData = malloc(sizeof(ClientRequestData));
    if(requestData == NULL){
        close(client_fd);
        return -2;
    }
    requestData->client_fd = client_fd;
    memcpy(requestData->requestBuff, requestBuffer, PACKET_REQUEST_SIZE);

    ThreadTask task = {
        .type = CLIENT_TASK,
        .priority = priority,
        .execute = handleClientThreadTasks,
        .data =requestData,
        .resumable = 0
    };

    enqueueTask(task);
    return 0;
}