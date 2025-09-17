#include "../include/socketSetup.h"
#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

int create_listening_socket(uint16_t port){
    int server_socket_fd = socket(AF_INET, SOCK_STREAM, 0);
	if (server_socket_fd < 0) {
		perror("socket");
		return -1;
	}

    //Allow reuse of addresses (prevents "address already in use" error weirdness)
	int enable = 1;
	if (setsockopt(server_socket_fd, SOL_SOCKET, SO_REUSEADDR, &enable, sizeof(enable)) < 0) {
		perror("setsockopt(SO_REUSEADDR)");
		close(server_socket_fd); 
		return -1;
	}

    struct sockaddr_in server_address; //use defined struct to match ip4 props
	memset(&server_address, 0, sizeof(server_address)); //zero out the struct to avoid lingering data


	server_address.sin_family = AF_INET; //set family to ip4
	server_address.sin_addr.s_addr = htonl(INADDR_ANY); //INADDR_ANY means listen on all interfaces
	server_address.sin_port = htons((uint16_t)port); //convert port to network byte order

	//bind the file descriptor to the address and port (so that we can connect to it)
	if (bind(server_socket_fd, (struct sockaddr *)&server_address, sizeof(server_address)) < 0) { 
		perror("bind");
		close(server_socket_fd); //close if binding somehow fails
		return -1;
	}
	
	// A larger backlog here allows more connections to be queued (although accept is the one that actually handles them)
	// By setting this to 128, we can confirm that 128 connections can be queued (ie the client request wont timeout) 
	if (listen(server_socket_fd, 128) < 0) { 
		perror("listen");
		close(server_socket_fd);
		return -1;
	}
	// Return the file descriptor for the socket 
	return server_socket_fd;
}