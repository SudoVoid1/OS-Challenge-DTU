#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/types.h>

// POSIX standard functions
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/in.h>

// Headers created by us
#include "include/handleRequest.h"
#include "include/queue_fifo.h"
#include "include/socketSetup.h"
#include "include/threadPool.h"
#include "include/timelog.h"

// provided by Xefa
#include "include/messages.h"

static volatile sig_atomic_t should_exit = 0;
volatile atomic_int shutdown_requested;

// Global log file handle for request timing (opened in main)
FILE *g_logf = NULL;

/**
 * @brief Handle SIGINT (CTRL-C) and SIGTERM (kill) signals
 */
static void handle_exit(int signum)
{
    (void)signum;
    should_exit = 1;
    shutdown_requested = 1;
}

/**
 * @brief   Handle the parsing of the port argument.
 */
uint16_t parse_port(const char *arg, int default_port)
{
    if (arg == NULL)
        return default_port;

    char *end_ptr = NULL;
    long value = strtol(arg, &end_ptr, 10);

    if (
        end_ptr == arg      // no characters were converted
        || *end_ptr != '\0' // there are invalid characters in the string
        || value <= 0       // port is too small
        || value > 65535    // port is too large
    )
    {
        return default_port;
    }

    return (uint16_t)value;
}

/**
 * @brief   Main function of the FIFO server (baseline - no priority scheduling)
 */
int main(int argc, char *argv[])
{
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

    // Parse the port number
    uint16_t port = parse_port(argv[1], -1);
    if (port <= 0)
        exit(EXIT_FAILURE);

    // Handle signals
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handle_exit;
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    // Open log file if logging is enabled
    if (logging_enabled)
    {
        g_logf = fopen("server_fifo.log", "w");
        if (!g_logf)
            perror("fopen(server_fifo.log)");
        else
            fprintf(g_logf, "thread,priority,start_ns,end_ns,duration_ns,answer\n");
    }

    // Initialize FIFO queue (no priority ordering)
    initQueueFIFO();

    // Initialize the thread pool
    createThreadPool();
    shutdown_requested = 0;

    // Create the listening socket
    int server_socket_fd = create_listening_socket(port);
    if (server_socket_fd < 0)
        exit(EXIT_FAILURE);

    // Main server loop
    while (!should_exit)
    {
        struct sockaddr_in client_address;
        socklen_t client_len = sizeof(client_address);

        int client_fd = accept(server_socket_fd, (struct sockaddr *)&client_address, &client_len);

        if (client_fd < 0)
        {
            if (errno == EINTR && should_exit)
                break;
            if (errno == EINTR)
                continue;
            perror("accept");
            continue;
        }

        if (handleRequest(client_fd) < 0)
        {
            perror("client");
            exit(EXIT_FAILURE);
        }
    }

    // Cleanup
    close(server_socket_fd);
    cleanUpThreads();

    if (g_logf)
        fclose(g_logf);

    return EXIT_SUCCESS;
}

