#ifndef HANDLECLIENT_H
#define HANDLECLIENT_H

#include "common.h"
#define CHUNKSIZE 100000;
int handle_client(int client_fd, struct sockaddr_in client_address);
void handleClientThreadTask(void* data);
void handleClientThreadTasks(void *data);
#endif 
