
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// POSIX standard functions
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/in.h>

// provided by Xefa
#include "messages.h"

#define PACKET_HASH_SIZE 32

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
    uint8_t hash[PACKET_HASH_SIZE];

    // memcpy(destination, source, size)
    //      copies 32 bytes (length of hash) from the request buffer
    //      (starting at PACKET_REQUEST_HASH_OFFSET)
    //      to the hash array
    memcpy(hash, request + PACKET_REQUEST_HASH_OFFSET, PACKET_HASH_SIZE);

    // Convert from big-endian to host byte order
    for (int i = 0; i < PACKET_HASH_SIZE; i += 8)
    {
        // Convert each 8-byte chunk from big-endian to little-endian
        uint64_t *chunk = (uint64_t *)(hash + i);
        *chunk = be64toh(*chunk);
    }

    // 2. Extract START and END

    // Convert from big-endian to host byte order
    //      -> we're dereferencing a pointer to uint64_t
    //      -> so we're accessing 8 bytes at a time
    //      -> we don't need memcopy here
    uint64_t start = be64toh(*(uint64_t *)(request + PACKET_REQUEST_START_OFFSET));
    uint64_t end = be64toh(*(uint64_t *)(request + PACKET_REQUEST_END_OFFSET));

    // 3. Extract PRIORITY

    // We don't need memcopy, because prio is just one byte
    // Convert from big-endian to host byte order
    uint8_t prio = request[PACKET_REQUEST_PRIO_OFFSET];
    prio = be32toh(prio);

    /* *****
    ACTUAL DEHASHING LOGIC
    ***** */

    uint64_t answer = bruteforce(hash, start, end, prio);

    /* *****
    SEND RESPONSE PACKET
    ***** */

    // Buffer for response
    uint8_t response[PACKET_RESPONSE_SIZE];
    // Answer in big-endian/network order
    uint64_t answer_be = htobe64(answer);
    // Write the answer into the response buffer
    memcpy(response, &answer_be, 8);

    // Keep track of total bytes sent
    ssize_t total_sent = 0, sent = 0;

    // Send the actual response
    while (total_sent < PACKET_RESPONSE_SIZE)
    {
        // Write returns number of bytes sent
        sent = write(client_fd, response + total_sent, PACKET_RESPONSE_SIZE - total_sent);

        // Check for write error
        if (sent <= 0)
            return -1;

        // Increment total bytes sent
        total_sent += sent;
    }

    // Success
    return 0;
}

int start_listening(uint16_t port)
{

    printf("##### START LISTENING #####\n");

    /* *******
    Create server socket
    ******** */

    // server_fd = server file descriptor (listening socket)
    int server_fd;

    // Create socket
    // socket(domain, type, protocol) returns a file descriptor (server_fd) for the new socket
    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    printf("The server_fd is: %d\n", server_fd);

    // Check for socket creation error
    if (server_fd < 0)
    {
        perror("socket");
        exit(1);
    }

    /* *******
    Bind the socket to any address and the given port
    ******** */

    // sockaddr_in = structure for IPv4 addresses
    struct sockaddr_in addr;

    // addrlen = size of the address structure, stored in a variable of type socklen_t
    socklen_t addrlen = sizeof(addr);

    // Clear the address structure
    /*
        Why ?
        -> To avoid any garbage values in the structure that could lead to unexpected behavior.
        -> For example, in a struct sockaddr_in, this ensures fields like sin_family, sin_port, and sin_addr are properly initialized before being explicitly set.
    */
    memset(&addr, 0, sizeof(addr));

    // Set address family, IP address, and port
    addr.sin_family = AF_INET;                // IPv4
    addr.sin_addr.s_addr = htonl(INADDR_ANY); // Accept connections from any IP address (convert to network byte order)
    addr.sin_port = htons(port);              // Port number (convert to network byte order)

    // Bind the socket and check for errors
    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0)
    {
        perror("bind");
        exit(1);
    }

    /* *******
    Listen for incoming connections
    ******** */

    // Listen for incoming connections
    /*
    Second argument of listen(sockfd, backlog) is the BACKLOG:
        - maximum length of the queue of pending connections
        - each connection involves a 3-way handshake (SYN, SYN-ACK, ACK), which takes time
        - a larger backlog allows the server to handle more simultaneous connection attempts
        - too large a backlog can waste system resources
    */
    if (listen(server_fd, 128) < 0)
    {
        perror("listen");
        exit(1);
    }

    printf("Server listening on port %d...\n", port);

    /* *******
    Accept and handle incoming connections
    ******** */

    // client_fd = client connection socket (accepted connection)
    int client_fd;

    // Main loop: accept and handle incoming connections
    // until the program is terminated (e.g., via Ctrl+C)
    while (1)
    {
        // Accept a new connection
        client_fd = accept(server_fd, (struct sockaddr *)&addr, &addrlen);

        printf("Accepted connection from %s:%d\n",
               inet_ntoa(addr.sin_addr), ntohs(addr.sin_port));

        // Check for accept error
        if (client_fd < 0)
        {
            perror("accept");
            continue;
        }

        // Handle one request per connection
        handle_request(client_fd);
        // Close the client connection
        close(client_fd);
    }

    // Close the server socket (unreachable code)
    close(server_fd);
    return 0;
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
    else
    {
        uint16_t port = (uint16_t)atoi(argv[1]);
        start_listening(port);
    }

    // Exit code 0
    return 0;
}
