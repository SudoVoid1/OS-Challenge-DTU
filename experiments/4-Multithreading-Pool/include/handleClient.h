#ifndef HANDLECLIENT_H
#define HANDLECLIENT_H

#include <netinet/in.h>


int handle_client(int client_fd, struct sockaddr_in client_address);
void handleClientThreadTask(void* data);
void handleClientThreadTasks(void *data);
#endif 
