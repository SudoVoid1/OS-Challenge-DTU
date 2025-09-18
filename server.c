#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>
#include <signal.h>
#include <sys/_types/_ssize_t.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>

// POSIX standard functions
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/in.h>

//Headers created by us
#include "include/handleClient.h"
#include "include/socketSetup.h"
#include "include/utils.h"

// provided by Xefa
#include "messages.h"


static volatile sig_atomic_t should_exit = 0;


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
		if (handle_client(client_fd,client_address) < 0) {
			perror("client");
            exit(EXIT_FAILURE);
		}
		close(client_fd);
	}

	close(server_socket_fd); //Should_EXIT is true, so a signal to kill the server was made, so clean up.
	printf("Server shutting down.\n");
	return EXIT_SUCCESS;

}
