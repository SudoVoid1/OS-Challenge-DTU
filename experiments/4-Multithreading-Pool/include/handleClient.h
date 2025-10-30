#ifndef HANDLECLIENT_H
#define HANDLECLIENT_H

#include "common.h"

int handleClient(int client_fd, struct sockaddr_in client_address);
void handleClientThreadTask(void* data);

#endif 
