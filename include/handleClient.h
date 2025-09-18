#ifndef HANDLECLIENT.H
#define HANDLECLIENT

#include <netinet/in.h>

int handle_client(int client_fd, struct sockaddr_in client_address);

#endif 
