#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <stdatomic.h>

// POSIX standard functions
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/in.h>

// Headers created by us
#include "include/handleClient.h"
#include "include/handleRequest.h"
#include "include/queue.h"
#include "include/socketSetup.h"
#include "include/threadPool.h"

// provided by Xefa
#include "include/messages.h"

static volatile sig_atomic_t should_exit = 0;
volatile atomic_int shutdown_requested;
// Global log file handle for request timing (opened in main)
FILE *g_logf = NULL;

/**
 * @brief Handle SIGINT (CTRL-C) and SIGTERM (kill) signals
 *
 * This function sets the should_exit flag to 1 when a SIGINT or SIGTERM signal is received.
 *
 * @param signum The signal number (not used)
 */
static void handle_exit(int signum)
{
    (void)signum;    // voids the original signal, preventing it from killing the server immediately
    should_exit = 1; // instead changes the flag and allows the server to clean up
    shutdown_requested = 1;
}

/**
 * @brief   Handle the parsing of the port argument.
 *
 * If the argument is NULL or invalid (too small or too large), returns the default port.
 *
 * @param   arg                 The port number as a string
 * @param   default_port        The default port to return if the argument is invalid
 * @return  uint16_t            The parsed port number or the default port
 */
uint16_t parse_port(const char *arg, int default_port)
{

    if (arg == NULL)
        return default_port;

    // end_ptr will point to the first invalid character in arg
    char *end_ptr = NULL;
    // strtol converts a string to a long integer.
    // ->   the second argument is a pointer that will be set to point
    //      to the first invalid character in the string
    long value = strtol(arg, &end_ptr, 10);

    // valid parsed port?
    if (
        end_ptr == arg      // no characters were converted
        || *end_ptr != '\0' // there are invalid characters in the string
        || value <= 0       // port is too small
        || value > 65535    // port is too large
    )
    {
        // invalid port, return default
        return default_port;
    }

    // convert port from long to uint16_t
    return (uint16_t)value;
}

/**
 * @brief   Main function of the server program.
 *
 * @param   argc    The number of command-line arguments
 * @param   argv    Array of command-line arguments (pointer to first argument)
 * @return  int     Exit status
 */
int main(int argc, char *argv[])
{

    // There must at least exactly 1 user argument (the port number)
    // and at most 2 arguments (optional logging boolean)
    if (argc < 2 || argc > 3)
    {
        fprintf(stderr, "Usage: %s <port> [log]\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    // Check if logging is enabled
    int logging_enabled = 0;
    if (argc == 3)
    {
        if (strcmp(argv[2], "log") == 0)
        {
            logging_enabled = 1;
            printf("Logging enabled.\n");
        }
        else
        {
            fprintf(stderr, "Invalid logging argument. Use 'log' to enable logging.\n");
            exit(EXIT_FAILURE);
        }
    }

    // Parse the port number from the command line argument
    uint16_t port = parse_port(argv[1], -1);

    // If the port is invalid, exit the program
    if (port <= 0)
        exit(EXIT_FAILURE);

    // Handle SIGINT (CTRL-C) and SIGTERM (kill) signals
    // This allows the server to clean up and exit gracefully
    // instead of being killed immediately
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handle_exit;
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    // Open log file if logging is enabled
    if (logging_enabled)
    {
        // Open log file before starting to accept connections
        // This will be created in the server's working directory
        // If it already exists, it will be overwritten
        g_logf = fopen("server.log", "w");

        if (!g_logf)
            perror("fopen(server.log)");
        else
            fprintf(g_logf, "thread,priority,start_ns,end_ns,duration_ns,answer\n");
    }

    // Initializes the priority queue for requests
    initQueue();

    // Initializes the thread pool
    createThreadPool();
    shutdown_requested = 0;

    // Create the listening socket and
    // bind it to the argument (or default) port.
    int server_socket_fd = create_listening_socket(port);

    // If the socket creation fails, exit the program
    if (server_socket_fd < 0)
        exit(EXIT_FAILURE);

    // Debug
    // printf("Server listening on port %d\n", port);

    // Main server loop
    while (!should_exit)
    {
        struct sockaddr_in client_address;
        socklen_t client_len = sizeof(client_address); // _t stands for "type"

        // Accept connection from client
        //      -> this uses the specifications that we defined in socketSetup.c
        //      -> i.e. IPv4, TCP, all interfaces, specified port
        int client_fd = accept(server_socket_fd, (struct sockaddr *)&client_address, &client_len);
        // 1. server_socket_fd:                     the listening socket file descriptor (returned by create_listening_socket in socketSetup.c)
        // 2. (struct sockaddr *)&client_address:   pointer to a sockaddr_in struct that will be filled with the client's address information
        // 3. &client_len:                          pointer to a socklen_t variable that initially contains the size of the client_address struct, and will be updated

        if (client_fd < 0)
        {
            // If the signal is interrupted and we should exit, break the loop
            if (errno == EINTR && should_exit)
                break;
            // If the accept call was interrupted by a signal, retry
            if (errno == EINTR)
                continue;
            // If the accept fails (but was not interrupted), print the error and continue
            perror("accept");
            continue;
        }

        if(handleRequest(client_fd) < 0){
            perror("client");
            exit(EXIT_FAILURE);
        }
        
        
        // Close the client socket after handling
        // close(client_fd);
    }

    // Should_EXIT is true
    //      --> a signal to kill the server was made
    //      --> clean up
    close(server_socket_fd);

    // Close log file if opened
    if (g_logf)
        fclose(g_logf);

    // Free memory for threads when server shuts down
    cleanUpThreads();
    
    // Debug
    printf("\nServer shutting down.\n");

    // Clean up resources and exit
    return EXIT_SUCCESS;
}
