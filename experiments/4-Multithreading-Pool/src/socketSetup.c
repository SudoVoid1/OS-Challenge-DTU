#include "../include/socketSetup.h"

/**
 * @brief 	Create a listening socket object and bind it to the specified port.
 *
 * @param 	port 	The port to bind the socket to
 * @return 	int 	The file descriptor of the created socket, or -1 on failure
 */
int createListeningSocket(uint16_t port)
{
	// Create a TCP listening socket
	// 	--> AF_INET means IPv4
	// 	--> type SOCK_STREAM means TCP (as opposed to UDP which is SOCK_DGRAM)
	// 	--> 0 means to use the default protocol for TCP
	int serverSocketFd = socket(AF_INET, SOCK_STREAM, 0);

	// Socket creation failed
	if (serverSocketFd < 0)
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
	if (setsockopt(serverSocketFd, SOL_SOCKET, SO_REUSEADDR, &enable, sizeof(enable)) < 0)
	{
		perror("setsockopt(SO_REUSEADDR)");
		close(serverSocketFd);
		return -1;
	}

	// Define the server address struct, which will hold
	// 		-> the address family 			(IPv4 = AF_INET)
	// 		-> the IP address to bind to 	(INADDR_ANY means all interfaces)
	// 		-> the port number				(in network byte order)
	struct sockaddr_in serverAddress;

	memset(&serverAddress, 0, sizeof(serverAddress)); // zero out the struct to avoid lingering data
	serverAddress.sin_family = AF_INET;				// set family to ip4
	serverAddress.sin_addr.s_addr = htonl(INADDR_ANY); // INADDR_ANY means listen on all interfaces
	serverAddress.sin_port = htons((uint16_t)port);	// convert port to network byte order

	// Bind the server socket to the server address and port
	if (bind(serverSocketFd, (struct sockaddr *)&serverAddress, sizeof(serverAddress)) < 0)
	{
		perror("bind");
		close(serverSocketFd); // close if binding somehow fails
		return -1;
	}

	// A larger backlog allows more connections to be queued
	// 		-> 	by setting this to 128, we can confirm that 128 connections
	//			can be queued (ie the client request wont timeout)
	//		-> 	accept() will then take connections from this queue
	//		-> 	If the queue is full, clients will receive a connection refused error
	if (listen(serverSocketFd, 128) < 0)
	{
		perror("listen");
		close(serverSocketFd);
		return -1;
	}

	// Return the file descriptor for the listening socket to the caller (main)
	return serverSocketFd;
}