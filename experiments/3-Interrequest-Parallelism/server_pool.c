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

// Our new thread pool
#include "include/threadpool.h"

// Headers created by us
#include "include/handleClient.h"
#include "include/socketSetup.h"
#include "include/utils.h"

// provided by Xefa
#include "include/messages.h"

// --- Global state ---
static volatile sig_atomic_t should_exit = 0;
// Global log file handle (opened in main)
// This IS shared by all threads. timelog.h handles the mutex.
FILE *g_logf = NULL;
// The global thread pool
thread_pool_t *pool = NULL;

/**
 * @brief Handle SIGINT (CTRL-C) and SIGTERM (kill) signals
 */
static void handle_exit(int signum)
{
    (void)signum;
    should_exit = 1;

    // If we are in accept(), it won't return.
    // A common trick is to shut down the read end of the socket.
    // Or, more simply, we can just let the main loop check the flag.
    // For a thread pool, we must trigger the shutdown.
    if (pool)
    {
        printf("\nSignal received, shutting down thread pool...\n");
        // This will stop new tasks and wait for existing ones
        thread_pool_destroy(pool);
        pool = NULL; // Mark as destroyed
    }
}

// --- parse_port() function remains identical ---
// ... (omitted for brevity)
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
// --- end of parse_port() ---

// --- Task-specific data structure ---
// We need this to pass *both* FD and address to the handler task
typedef struct
{
    int client_fd;
    struct sockaddr_in client_address;
} client_task_args_t;

/**
 * @brief   This is the function that our worker threads will execute.
 *
 * It unpacks the arguments, calls the original handle_client,
 * and then frees the argument struct.
 *
 * @param   arg     A void pointer to a client_task_args_t struct.
 */
void handle_client_task(void *arg)
{
    client_task_args_t *task_args = (client_task_args_t *)arg;

    // Call the original client handler
    handle_client(task_args->client_fd, task_args->client_address);

    // handle_client() is responsible for closing the client_fd

    // Free the heap-allocated argument struct
    free(task_args);
}

/**
 * @brief   Main function of the thread pool server.
 */
int main(int argc, char *argv[])
{
    // --- Argument parsing remains identical ---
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
    uint16_t port = parse_port(argv[1], -1);
    if (port <= 0)
        exit(EXIT_FAILURE);
    // --- End of argument parsing ---

    // --- Signal Handling Setup ---
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handle_exit;
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
    // We ignore SIGPIPE, which happens if we write to a closed socket
    // The send_n() function will just return -1, which is fine.
    sa.sa_handler = SIG_IGN;
    sigaction(SIGPIPE, &sa, NULL);
    // --- End of Signal Handling ---

    // --- Log file setup remains identical ---
    if (logging_enabled)
    {
        g_logf = fopen("server_pool.log", "w");
        if (!g_logf)
            perror("fopen(server_pool.log)");
        else
            fprintf(g_logf, "tid,priority,start_ns,end_ns,duration_ns,answer\n");
    }
    // --- End of log file setup ---

    // --- Socket setup remains identical ---
    int server_socket_fd = create_listening_socket(port);
    if (server_socket_fd < 0)
        exit(EXIT_FAILURE);
    // --- End of socket setup ---

    // #################################################
    // ###      CREATE THE THREAD POOL               ###
    // #################################################

    // Create a pool with 0 (auto-detect) threads and a queue of 1024 tasks
    pool = thread_pool_create(0, 1024);
    if (pool == NULL)
    {
        fprintf(stderr, "Failed to create thread pool.\n");
        close(server_socket_fd);
        exit(EXIT_FAILURE);
    }

    printf("Server (thread pool) listening on port %d\n", port);

    // #################################################
    // ###          MAIN SERVER LOOP (MODIFIED)      ###
    // #################################################
    while (!should_exit)
    {
        struct sockaddr_in client_address;
        socklen_t client_len = sizeof(client_address);

        int client_fd = accept(server_socket_fd, (struct sockaddr *)&client_address, &client_len);

        if (client_fd < 0)
        {
            if (errno == EINTR && should_exit)
                break; // Signal handler caused this
            if (errno == EINTR)
                continue;
            perror("accept");
            continue;
        }

        // --- Dispatch-to-Pool Logic ---

        // We must heap-allocate the arguments for the task
        // because the main loop will continue immediately.
        client_task_args_t *task_args = (client_task_args_t *)malloc(sizeof(client_task_args_t));
        if (task_args == NULL)
        {
            perror("malloc");
            close(client_fd);
            continue;
        }

        task_args->client_fd = client_fd;
        task_args->client_address = client_address;

        // Add the task to the pool's queue
        if (thread_pool_add_task(pool, handle_client_task, (void *)task_args) != 0)
        {
            // Pool queue is full or shutting down
            fprintf(stderr, "Failed to add task to pool, dropping client.\n");
            free(task_args);
            close(client_fd);
        }

        // -> The main loop continues *immediately* to accept()
    }
    // #################################################
    // ###        END OF MAIN SERVER LOOP            ###
    // #################################################

    // --- Cleanup ---
    // (The signal handler already called thread_pool_destroy)
    if (pool != NULL)
    {
        // This runs if the loop exited without a signal (e.g., error)
        thread_pool_destroy(pool);
    }

    close(server_socket_fd);

    if (g_logf)
        fclose(g_logf);

    printf("\nServer (thread pool) shutting down.\n");

    return EXIT_SUCCESS;
}