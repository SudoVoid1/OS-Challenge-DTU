#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>

// POSIX standard functions
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/in.h>

//Headers created by us
#include "include/socketSetup.h"

// provided by Xefa
#include "messages.h"


static volatile sig_atomic_t should_exit = 0;

// Forward declaration for bruteforce implementation in src/bruteforce.c
uint64_t bruteforce(const uint8_t *hash_be, uint64_t start_be, uint64_t end_be, uint8_t prio_be);

/*
This function handles a single client request.

Input:
    - client_fd: file descriptor for the connected client socket
        - A file descriptor is a small, non-negative integer that uniquely identifies a file, socket, or other I/O resource in an operating system
        - When you call a function like socket() to create a new socket, the function returns an int value, which is the file descriptor.
*/
int handle_request(int client_fd)
{

    printf("##### HANDLE REQUEST #####\n");

    // Buffer for request
    uint8_t request[PACKET_REQUEST_SIZE]; // list of bytes

    // ssize_t is used for byte counts
    ssize_t bytes_read = 0, total_read = 0;

    // read exactly PACKET_REQUEST_SIZE bytes
    while (total_read < PACKET_REQUEST_SIZE)
    {
        // read returns number of bytes read
        bytes_read = read(client_fd, request + total_read, PACKET_REQUEST_SIZE - total_read);

        // check for read error or connection closed
        if (bytes_read <= 0)
            // error -> return -1
            return -1;

        // increment the byte count
        total_read += bytes_read;
    }

    // Debug: print received hash
    printf("Received request for hash: ");
    for (int i = 0; i < PACKET_HASH_SIZE; i++)
    {
        printf("%02x", request[i]);
    }
    printf("\n");
    // end debug

    /* *****
    EXTRACT FIELDS FROM REQUEST
    ***** */

    // 1. Extract HASH

    // Parse request packet
    uint8_t hash_be[PACKET_HASH_SIZE]; // big-endian (network byte order)

    // memcpy(destination, source, size)
    //      copies 32 bytes (length of hash) from the request buffer
    //      (starting at PACKET_REQUEST_HASH_OFFSET)
    //      to the hash array
    memcpy(hash_be, request + PACKET_REQUEST_HASH_OFFSET, PACKET_HASH_SIZE);

    // 2. Extract START and END

    // Convert from big-endian to host byte order
    //      -> we're dereferencing a pointer to uint64_t
    //      -> so we're accessing 8 bytes at a time
    //      -> we don't need memcopy here
    uint64_t start_be = *(uint64_t *)(request + PACKET_REQUEST_START_OFFSET);
    uint64_t end_be = *(uint64_t *)(request + PACKET_REQUEST_END_OFFSET);

    // 3. Extract PRIORITY
    // Priority is a single byte, no conversion needed
    uint8_t prio = request[PACKET_REQUEST_PRIO_OFFSET];

    /* *****
    ACTUAL DEHASHING LOGIC
    ***** */

    uint64_t answer_be = bruteforce(hash_be, start_be, end_be, prio);
    // answer is big-endian!

    /* *****
    SEND RESPONSE PACKET
    ***** */

    // Buffer for response
    uint8_t response_be[PACKET_RESPONSE_SIZE];
    // Write the answer into the response buffer
    memcpy(response_be, &answer_be, 8);

    // Keep track of total bytes sent
    ssize_t total_sent = 0, sent = 0;

    // Send the actual response
    while (total_sent < PACKET_RESPONSE_SIZE)
    {
        // Write returns number of bytes sent
        sent = write(client_fd, response_be + total_sent, PACKET_RESPONSE_SIZE - total_sent);

        // Check for write error
        if (sent <= 0)
            return -1;

        // Increment total bytes sent
        total_sent += sent;
    }

    // Success
    return 0;
}


// Creates a mask for the sigint (CTRL-C) as to not kill the server right away
static void handle_sigint(int signum) {
	(void)signum; // voids the original signal, preventing it from killing the server immediately
	should_exit = 1; //instead changes the flag and allows the server to clean up
}

// Helper function to parse the port or selects a customizable default.
uint16_t parse_port(const char *arg, int default_port) {
	if (arg == NULL) return default_port;
	char *endptr = NULL;
	long value = strtol(arg, &endptr, 10);
    // Does a check to see if its a valid port to use
	if (endptr == arg || *endptr != '\0' || value <= 0 || value > 65535) {
		return default_port;
	}
	return (uint16_t)value;
}

/*
This is the main function of the server program.

Input:
    - TCP port to listen on
*/
int main(int argc, char *argv[])
{

    printf("##### MAIN #####\n");

    // run the examples from examples.c
    // examples();
    
    if (argc != 2)
    {
        fprintf(stderr, "Usage: %s <port>\n", argv[0]);
        exit(EXIT_FAILURE);
    }
    
    uint16_t port = parse_port(argv[1], -1);
    if(port <=0 ) exit(EXIT_FAILURE);
    
    // Sets a handler for the parent process 
	struct sigaction sa;
	memset(&sa, 0, sizeof(sa));
	sa.sa_handler = handle_sigint;
	sigaction(SIGINT, &sa, NULL);
	sigaction(SIGTERM, &sa, NULL);
    
    // Calls to create_listening_socket to create the socket and bind it to the port given in argc.
	int server_socket_fd = create_listening_socket(port);
	if (server_socket_fd < 0) {
		// If the socket creation fails, exit the program since we dont have a server
		exit(EXIT_FAILURE);
	}

	printf("Server listening on port %d\n", port);

    while (!should_exit) {
		struct sockaddr_in client_address;
		socklen_t client_len = sizeof(client_address);
		int client_fd = accept(server_socket_fd, (struct sockaddr *)&client_address, &client_len); 
		//accepts a connection from the client and returns a new socket file descriptor (so that we can read and write to it)
		if (client_fd < 0) {
			if (errno == EINTR && should_exit) break; //if the signal is interrupted and we should exit, break the loop
			if (errno == EINTR) continue; 
			perror("accept"); //if the accept fails, print the error and continue
			continue;
		}

		// Handle the client 
		if (handle_request(client_fd) < 0) {
			perror("client");
            exit(EXIT_FAILURE);
		}
		close(client_fd);
	}

	close(server_socket_fd); //Should_EXIT is true, so a signal to kill the server was made, so clean up.
	printf("Server shutting down.\n");
	return EXIT_SUCCESS;

}
