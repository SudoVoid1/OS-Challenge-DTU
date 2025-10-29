#ifndef HANDLEREQUEST_H
#define HANDLEREQUEST_H

#include "../include/queue.h"
#include "../include/handleClient.h"
#include "../include/utils.h"
#include "../include/messages.h"
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

typedef struct{
    int client_fd;
    uint8_t requestBuff[PACKET_REQUEST_SIZE];
} ClientRequestData;


int handleRequest(int client_fd);

#endif