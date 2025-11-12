#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h> // For waitpid()

// POSIX standard functions
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/in.h>

// Headers created by us
#include "include/handleClient.h"
#include "include/socketSetup.h"
#include "include/utils.h"

// provided by Xefa
#include "include/messages.h"

// --- Global state ---
static volatile sig_atomic_t should_exit = 0;
// Global log file handle (opened in main)
// Each child process will inherit a *copy* of this file descriptor.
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
    should_exit = 1; // instead changes the flag and allows the server to clean
}

/**
 * @brief Handle SIGCHLD to prevent zombie processes
 *
 * When a child process exits, it sends a SIGCHLD signal to the parent.
 * We must "reap" the child by calling waitpid() to clean up its resources.
 * We use a loop with WNOHANG to reap all children that may have exited.
 *
 * @param signum The signal number (not used)
 */
static void handle_sigchld(int signum)
{
    (void)signum;
    // -1 means wait for any child process
    // NULL means we don't care about the exit status
    // WNOHANG means don't block if no child has exited
    while (waitpid(-1, NULL, WNOHANG) > 0)
    {
        // Keep reaping children until there are no more
    }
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
 * @brief   Main function of the multiprocessing server.
 *
 * @param   argc    The number of command-line arguments
 * @param   argv    Array of command-line arguments (pointer to first argument)
 * @return  int     Exit status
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

    // Handle graceful exit (SIGINT, SIGTERM)
    sa.sa_handler = handle_exit;
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    // Handle child reaping (SIGCHLD)
    // -> This is CRITICAL for a fork-based server
    sa.sa_handler = handle_sigchld;
    sa.sa_flags = SA_RESTART | SA_NOCLDSTOP; // Restart syscalls, only get signal on exit
    if (sigaction(SIGCHLD, &sa, 0) == -1)
    {
        perror("sigaction(SIGCHLD)");
        exit(EXIT_FAILURE);
    }
    // --- End of Signal Handling ---

    // --- Log file setup ---
    if (logging_enabled)
    {
        // FIXED: Use "w" (write/truncate) mode to create a fresh log
        // This stops the repeated headers on every server restart.
        g_logf = fopen("server_mp.log", "w");

        if (!g_logf)
            perror("fopen(server_mp.log)");
        else
        {
            // Write the header *once* when the main parent server starts
            fprintf(g_logf, "pid,priority,start_ns,end_ns,duration_ns,answer\n");
            // NEW: Immediately flush the header to disk before forking
            fflush(g_logf);
        }
    }
    // --- End of log file setup ---

    // --- Socket setup remains identical ---
    int server_socket_fd = create_listening_socket(port);
    if (server_socket_fd < 0)
        exit(EXIT_FAILURE);

    printf("Server (multiprocessing) listening on port %d\n", port);
    // --- End of socket setup ---

    // #################################################
    // ###          MAIN SERVER LOOP (MODIFIED)      ###
    // #################################################
    while (!should_exit)
    {
        struct sockaddr_in client_address;
        socklen_t client_len = sizeof(client_address);

        // Accept connection from client
        int client_fd = accept(server_socket_fd, (struct sockaddr *)&client_address, &client_len);

        if (client_fd < 0)
        {
            // If the signal is interrupted and we should exit, break the loop
            if (errno == EINTR && should_exit)
                break;
            // If the accept call was interrupted by a signal (e.g., SIGCHLD), retry
            if (errno == EINTR)
                continue;
            // If the accept fails (but was not interrupted), print the error and continue
            perror("accept");
            continue;
        }

        // --- Fork-per-client logic ---
        pid_t pid = fork();

        if (pid < 0)
        {
            // Fork failed
            perror("fork");
            close(client_fd); // Close the client socket
            continue;         // Parent continues to accept
        }

        if (pid == 0)
        {
            // --- Child Process ---
            // The child does not need the listening socket
            close(server_socket_fd);

            // Handle the client (this is the blocking, CPU-intensive call)
            handle_client(client_fd, client_address);

            // Child process *should not* close the global log file
            // It just needs to flush its buffer, which timelog.h does.
            // if (g_logf)
            //     fclose(g_logf); // This can cause issues, parent still needs it

            // Child process is done, exit
            // (client_fd is closed inside handle_client)
            exit(EXIT_SUCCESS);
        }
        else
        {
            // --- Parent Process ---
            // The parent does not need the client-specific socket
            close(client_fd);
            // The parent immediately loops back to accept() a new client
        }
    }
    // #################################################
    // ###        END OF MAIN SERVER LOOP            ###
    // #################################################

    // --- Cleanup ---
    // (Only the parent process reaches this point)
    close(server_socket_fd);

    // Close log file if opened
    if (g_logf)
        fclose(g_logf);

    printf("\nServer (multiprocessing) shutting down.\n");

    return EXIT_SUCCESS;
}
