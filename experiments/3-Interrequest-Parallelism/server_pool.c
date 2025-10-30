#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <netinet/in.h>

#include "include/threadpool.h"
#include "include/handleClient.h"
#include "include/socketSetup.h"
#include "include/utils.h"
#include "include/messages.h"

// Logging
#include "src/timelog.h"

/* --------------------------------- GLOBALS -------------------------------- */

// Volatile indicates that this variable may be changed by something outside normal program flow
// sig_atomic_t ensures atomic reads/writes (safe in signal handlers)
static volatile sig_atomic_t should_exit = 0;

FILE *g_logf = NULL;
thread_pool_t *pool = NULL;

static void handle_exit(int signum)
{
    (void)signum; // Unused parameter
    should_exit = 1;
}

// Parse the port from a string argument
uint16_t parse_port(const char *arg, int default_port)
{
    if (arg == NULL)
        return default_port;
    char *end_ptr = NULL;
    long value = strtol(arg, &end_ptr, 10);
    if (end_ptr == arg || *end_ptr != '\0' || value <= 0 || value > 65535)
        return default_port;
    return (uint16_t)value;
}

// Task wrapper for handle_client
typedef struct
{
    int client_fd;
    struct sockaddr_in client_address;
} client_task_args_t;

// Handle client based on task arguments
void handle_client_task(void *arg)
{
    client_task_args_t *task_args = (client_task_args_t *)arg;
    // Call the actual client handler
    handle_client(task_args->client_fd, task_args->client_address);
    // Clean up
    free(task_args);
}

int main(int argc, char *argv[])
{
    // Argument parsing
    if (argc < 2 || argc > 3)
    {
        fprintf(stderr, "Usage: %s <port> [log]\n", argv[0]);
        exit(EXIT_FAILURE);
    }
    int logging_enabled = 0;
    if (argc == 3 && strcmp(argv[2], "log") == 0)
    {
        logging_enabled = 1;
        printf("Logging enabled.\n");
    }

    // Parse port
    uint16_t port = parse_port(argv[1], -1);
    if (port <= 0)
        exit(EXIT_FAILURE);

    // Setup signal handlers
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handle_exit;
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
    sa.sa_handler = SIG_IGN;
    sigaction(SIGPIPE, &sa, NULL);

    // Log file setup
    if (logging_enabled)
    {

        // Open the file handle
        g_logf = fopen("server_pool.log", "w");
        if (!g_logf)
            perror("fopen(server_pool.log)");

        // Initialize the in-memory buffer
        // (included from timelog.h)
        log_init();
    }
    // --- End of log file setup ---

    // ... (Socket setup is unchanged) ...
    int server_socket_fd = create_listening_socket(port);
    if (server_socket_fd < 0)
        exit(EXIT_FAILURE);

    // --- Create Thread Pool ---
    pool = thread_pool_create(0, 1024);
    if (pool == NULL)
    {
        fprintf(stderr, "Failed to create thread pool.\n");
        close(server_socket_fd);
        exit(EXIT_FAILURE);
    }

    printf("Server (thread pool) listening on port %d\n", port);

    // ... (Main server loop is unchanged) ...
    while (!should_exit)
    {
        struct sockaddr_in client_address;
        socklen_t client_len = sizeof(client_address);

        int client_fd = accept(server_socket_fd, (struct sockaddr *)&client_address, &client_len);

        if (client_fd < 0)
        {
            // This check now correctly breaks the loop on Ctrl+C
            if (errno == EINTR && should_exit)
                break;
            if (errno == EINTR)
                continue;
            perror("accept");
            continue;
        }

        client_task_args_t *task_args = (client_task_args_t *)malloc(sizeof(client_task_args_t));
        if (task_args == NULL)
        {
            perror("malloc");
            close(client_fd);
            continue;
        }

        task_args->client_fd = client_fd;
        task_args->client_address = client_address;

        if (thread_pool_add_task(pool, handle_client_task, (void *)task_args) != 0)
        {
            // This will now only happen if the pool is shutting down
            fprintf(stderr, "Failed to add task to pool (server shutting down?), dropping client.\n");
            free(task_args);
            close(client_fd);
        }
    }

    // --- Cleanup (MODIFIED) ---
    // The main thread *safely* arrives here after the loop breaks
    printf("\nShutting down...\n");

    if (pool != NULL)
    {
        // Now this is called safely from the main thread
        printf("Destroying thread pool (waiting for workers)...\n");
        thread_pool_destroy(pool);
        printf("Thread pool destroyed.\n");
    }
    close(server_socket_fd);

    // Dump the log buffer to the file
    if (g_logf)
    {
        printf("Dumping log buffer to file...\n");
        // log_dump_to_file() is from timelog.h
        // It writes the header AND the in-memory buffer
        log_dump_to_file(g_logf);
        fclose(g_logf);

        // log_cleanup() frees the in-memory buffer
        log_cleanup();
        printf("Log buffer dumped.\n");
    }

    printf("Server shutdown complete.\n");
    return EXIT_SUCCESS;
}
