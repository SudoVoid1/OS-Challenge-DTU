
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include "messages.h"

// Packet sizes from messages.h
#define REQUEST_SIZE PACKET_REQUEST_SIZE
#define RESPONSE_SIZE PACKET_RESPONSE_SIZE

/*
This function handles a single client request.

Input:
    - client_fd: file descriptor for the connected client socket
        - A file descriptor is a small, non-negative integer that uniquely identifies a file, socket, or other I/O resource in an operating system
        - When you call a function like socket() to create a new socket, the function returns an int value, which is the file descriptor.
*/
int handle_request(int client_fd)
{
    // Buffer for request and response
    uint8_t request[REQUEST_SIZE];
    uint8_t response[RESPONSE_SIZE];

    // ssize_t is used for byte counts
    ssize_t bytes_read = 0, total_read = 0;

    // read exactly REQUEST_SIZE bytes
    while (total_read < REQUEST_SIZE)
    {
        // read returns number of bytes read
        bytes_read = read(client_fd, request + total_read, REQUEST_SIZE - total_read);

        // check for read error or connection closed
        if (bytes_read <= 0)
            // error -> return -1
            return -1;

        // increment the byte count
        total_read += bytes_read;
    }

    // Parse request packet
    uint8_t hash[32];
    printf("Received request for hash: ");
    for (int i = 0; i < 32; i++)
    {
        printf("%02x", request[i]);
    }
    printf("\n");

    // Extract fields from the request
    // memcpy(destination, source, size)
    memcpy(hash, request + PACKET_REQUEST_HASH_OFFSET, 32);

    // Extract start, end, priority
    // Convert from big-endian to host byte order
    uint64_t start = be64toh(*(uint64_t *)(request + PACKET_REQUEST_START_OFFSET));
    uint64_t end = be64toh(*(uint64_t *)(request + PACKET_REQUEST_END_OFFSET));
    uint8_t prio = request[PACKET_REQUEST_PRIO_OFFSET];

    // TODO: Reverse hash logic here
    uint64_t answer = 69; // Placeholder answer

    // Prepare response packet (answer in big-endian/network order)
    uint64_t answer_be = htobe64(answer);

    // memcpy(destination address, source address, size in bytes)
    memcpy(response, &answer_be, 8);

    // First keep track of total bytes sent
    ssize_t total_sent = 0, sent = 0;

    // Send the actual response
    while (total_sent < RESPONSE_SIZE)
    {
        // write returns number of bytes sent
        sent = write(client_fd, response + total_sent, RESPONSE_SIZE - total_sent);

        // check for write error
        if (sent <= 0)
            return -1;

        // increment total bytes sent
        total_sent += sent;
    }

    // Success
    return 0;
}

int start_listening(uint16_t port)
{
    // server_fd = server file descriptor (listening socket)
    // client_fd = client connection socket (accepted connection)
    int server_fd, client_fd;

    // sockaddr_in = structure for IPv4 addresses
    struct sockaddr_in addr;

    // addrlen = size of the address structure, stored in a variable of type socklen_t
    socklen_t addrlen = sizeof(addr);

    // Create socket
    // socket(domain, type, protocol) returns a file descriptor (server_fd) for the new socket
    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    // Check for socket creation error
    if (server_fd < 0)
    {
        perror("socket");
        exit(1);
    }

    // Allow reuse of the address
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    // Bind socket to address and port
    // memset(pointer to memory, value to set, number of bytes)
    memset(&addr, 0, sizeof(addr));
    // Set address family, IP address, and port
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port);

    // Bind the socket
    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0)
    {
        perror("bind");
        exit(1);
    }

    // Listen for incoming connections
    if (listen(server_fd, 10) < 0)
    {
        perror("listen");
        exit(1);
    }

    printf("Server listening on port %d...\n", port);

    // Main loop: accept and handle incoming connections
    while (1)
    {
        client_fd = accept(server_fd, (struct sockaddr *)&addr, &addrlen);
        printf("Accepted connection from %s:%d\n",
               inet_ntoa(addr.sin_addr), ntohs(addr.sin_port));
        if (client_fd < 0)
        {
            perror("accept");
            continue;
        }
        // Handle one request per connection
        handle_request(client_fd);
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
