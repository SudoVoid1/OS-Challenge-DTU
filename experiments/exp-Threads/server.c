#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <pthread.h>
// POSIX standard functions
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/in.h>

// Headers created by us
#include "include/handleClient.h"
#include "include/socketSetup.h"
#include "include/worker.h"
#include "include/utils.h"

// provided by Xefa
#include "../../messages.h"

static volatile sig_atomic_t should_exit = 0;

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

    // There must be exactly 1 user argument (the port number)
    if (argc != 2)
    {
        fprintf(stderr, "Usage: %s <port>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    // Parse the port number from the command line argument
    uint16_t port = parse_port(argv[1], -1);
    if(port <=0 ) exit(EXIT_FAILURE);
    
    // Sets a handler for the parent process 
	struct sigaction sa;
	memset(&sa, 0, sizeof(sa));
	sa.sa_handler = handle_exit;
	sigaction(SIGINT, &sa, NULL);
	sigaction(SIGTERM, &sa, NULL);

    // Calls to create_listening_socket to create the socket and bind it to the port given in argc.
	int server_socket_fd = create_listening_socket(port);
	if (server_socket_fd < 0) {
		// If the socket creation fails, exit the program since we dont have a server
		exit(EXIT_FAILURE);
	}

    printf("Server listening on port %d\n", port);


	long num_cores = sysconf(_SC_NPROCESSORS_ONLN) - 1;
	if (num_cores <= 0) {
		num_cores = 1; // fallback default
	}
	printf("Spawning %ld worker threads\n", num_cores);

	for (long i = 0; i < num_cores; i++) {
		pthread_t tid;
		if (pthread_create(&tid, NULL, worker_loop, NULL) != 0) {
			perror("pthread_create");
			exit(EXIT_FAILURE);
		}
		pthread_detach(tid); // auto-cleanup
	}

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

		// Handle the client
        if (handle_client(client_fd, client_address) < 0)
        {
            // Close the client socket if handling failed
            close(client_fd);
            perror("client");
            exit(EXIT_FAILURE);
        }

		pthread_mutex_lock(&completed_mutex);
        for (int i = 0; i < completed_count; i++) {
            QueuedRequest* qr = completed_requests[i];
            if (qr->ready) {
                ssize_t sent = send_n(qr->client_fd, &qr->answer_BE, PACKET_RESPONSE_SIZE);
                if (sent != PACKET_RESPONSE_SIZE) {
                    perror("send_n");
                }
                close(qr->client_fd);
                free(qr);
                // Shift remaining entries
                for (int j = i + 1; j < completed_count; j++) {
                    completed_requests[j - 1] = completed_requests[j];
                }
                completed_count--;
                i--; 
            }
        }
        pthread_mutex_unlock(&completed_mutex);

	}
	while (atomic_load(&active_requests) > 0) {
		usleep(1000); // wait 1ms
	}
	pthread_mutex_lock(&completed_mutex);
        for (int i = 0; i < completed_count; i++) {
            QueuedRequest* qr = completed_requests[i];
            if (qr->ready) {
                ssize_t sent = send_n(qr->client_fd, &qr->answer_BE, PACKET_RESPONSE_SIZE);
                if (sent != PACKET_RESPONSE_SIZE) {
                    perror("send_n");
                }
                close(qr->client_fd);
                free(qr);
                // Shift remaining entries
                for (int j = i + 1; j < completed_count; j++) {
                    completed_requests[j - 1] = completed_requests[j];
                }
                completed_count--;
                i--; 
            }
        }
        pthread_mutex_unlock(&completed_mutex);
	printf("All requests processed. Shutting down.\n");
	//Should_EXIT is true, so a signal to kill the server was made, so clean up.
	close(server_socket_fd);
	printf("Server shutting down.\n");
	return EXIT_SUCCESS;

}


