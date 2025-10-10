#include "../include/socketSetup.h"
#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

/**
 * @brief 	Create a listening socket object and bind it to the specified port.
 *
 * @param 	port 	The port to bind the socket to
 * @return 	int 	The file descriptor of the created socket, or -1 on failure
 */
int create_listening_socket(uint16_t port)
{
	// Create a TCP listening socket
	// 	--> AF_INET means IPv4
	// 	--> type SOCK_STREAM means TCP (as opposed to UDP which is SOCK_DGRAM)
	// 	--> 0 means to use the default protocol for TCP
	int server_socket_fd = socket(AF_INET, SOCK_STREAM, 0);

	// Socket creation failed
	if (server_socket_fd < 0)
	{
		perror("socket");
		return -1;
	}

	// Allow reuse of addresses
	// (prevents "address already in use" error weirdness)

	// This int variable is used to enable the option
	int enable = 1;

	// setsockopt takes 4 arguments:
	// 		1. the socket file descriptor
	// 		2. the level at which the option is defined (SOL_SOCKET for socket-level options)
	// 		3. the option name (SO_REUSEADDR to allow reuse of local addresses)
	// 		4. a pointer to the option value (in this case, a pointer to the integer 'enable')
	// 		5. the size of the option value (sizeof(enable))
	// If it returns -1, an error occurred
	if (setsockopt(server_socket_fd, SOL_SOCKET, SO_REUSEADDR, &enable, sizeof(enable)) < 0)
	{
		perror("setsockopt(SO_REUSEADDR)");
		close(server_socket_fd);
		return -1;
	}

	// Define the server address struct, which will hold
	// 		-> the address family 			(IPv4 = AF_INET)
	// 		-> the IP address to bind to 	(INADDR_ANY means all interfaces)
	// 		-> the port number				(in network byte order)
	struct sockaddr_in server_address;

	memset(&server_address, 0, sizeof(server_address)); // zero out the struct to avoid lingering data
	server_address.sin_family = AF_INET;				// set family to ip4
	server_address.sin_addr.s_addr = htonl(INADDR_ANY); // INADDR_ANY means listen on all interfaces
	server_address.sin_port = htons((uint16_t)port);	// convert port to network byte order

	// Bind the server socket to the server address and port
	if (bind(server_socket_fd, (struct sockaddr *)&server_address, sizeof(server_address)) < 0)
	{
		perror("bind");
		close(server_socket_fd); // close if binding somehow fails
		return -1;
	}

	// A larger backlog allows more connections to be queued
	// 		-> 	by setting this to 128, we can confirm that 128 connections
	//			can be queued (ie the client request wont timeout)
	//		-> 	accept() will then take connections from this queue
	//		-> 	If the queue is full, clients will receive a connection refused error
	if (listen(server_socket_fd, 128) < 0)
	{
		perror("listen");
		close(server_socket_fd);
		return -1;
	}

	// Return the file descriptor for the listening socket to the caller (main)
	return server_socket_fd;
}