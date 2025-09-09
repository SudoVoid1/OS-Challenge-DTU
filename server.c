#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>    // For exit, atoi
#include <string.h>    // For memset
#include <unistd.h>    // For close
#include <arpa/inet.h> // For sockaddr_in, inet_ntoa, htons, h

void start_listening(uint16_t port)
{
    // Implementation of the server start logic
    printf("Initialising a server on port %u...\n", port);

    // Step 1: Create a TCP socket
    //  -> AF_INET: The address family for IPv4
    //  -> SOCK_STREAM: TCP (stream-based)
    //  -> 0: use default protocol for given socket type
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0)
    {
        perror("Socket failed");
        exit(EXIT_FAILURE);
    }

    // Optional: allow reuse of the address if program restarts quickly
    int opt = 1;
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
    {
        perror("Setsockopt failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }

    // Step 2: Define server address
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr)); // Clear memory
    server_addr.sin_family = AF_INET;             // IPv4
    server_addr.sin_addr.s_addr = INADDR_ANY;     // Accept connections from any IP
    server_addr.sin_port = htons(port);           // Convert port to network byte order

    // Step 3: Bind socket to IP/Port
    if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0)
    {
        perror("bind failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }

    // Step 4: Put socket into listening mode
    // Second argument: backlog (max number of pending connections)
    if (listen(server_fd, 5) < 0)
    {
        perror("Listen failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }

    printf("Server listening on port %d...\n", port);

    // Step 5: Accept a client connection
    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);

    int client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &client_len);
    if (client_fd < 0)
    {
        perror("Accept failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }

    printf("Client connected from %s:%d\n",
           inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));

    // (Here you could use recv() and send() to communicate with the client)

    // Close sockets after use
    close(client_fd);
    close(server_fd);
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
        // atoi = ascii to integer
        // -> convert the string to an integer
        // -> remove the leading zeros
        // (e.g. "000123" -> 123)
        uint16_t port = (uint16_t)atoi(argv[1]);

        start_listening(port);
    }

    // Exit code 0
    return 0;
}
