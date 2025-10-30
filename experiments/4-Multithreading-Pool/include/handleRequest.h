#ifndef HANDLEREQUEST_H
#define HANDLEREQUEST_H

#include "requestPacket.h"
#include "common.h"

typedef struct{
    int client_fd;
    uint8_t requestBuff[PACKET_REQUEST_SIZE];
} ClientRequestData;


int handleRequest(int client_fd);

#endif