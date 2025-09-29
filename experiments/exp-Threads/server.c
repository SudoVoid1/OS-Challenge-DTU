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

// Headers created by us
#include "../../include/handleClient.h"
#include "../../include/socketSetup.h"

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

static void handle_sigchld(int signum) {
	(void)signum; //voids the original signal and forces the child to clean up
	int saved_errno = errno;
	while (waitpid(-1, NULL, WNOHANG) > 0) {
	/*
	The while (waitpid(-1, NULL, WNOHANG) > 0); 
	construct is used to non-blockingly reap all terminated child processes (zombie processes)
	that are currently available for collection. The waitpid(-1, NULL, WNOHANG) function call, 
	when used in a loop, will return the process ID (PID) of each child that has terminated 
	and whose status has not yet been collected, as long as there are such children.
	*/
	}
	errno = saved_errno;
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
	
	// Sets a handler for the child processes
	struct sigaction sachld; 
	memset(&sachld, 0, sizeof(sachld));
	sachld.sa_handler = handle_sigchld; 
	sachld.sa_flags = SA_RESTART | SA_NOCLDSTOP;
	
	/*
	SA_RESTART ensures that certain system calls, such as read or write, are restarted after being interrupted by a signal, preventing them from returning with the error EINTR. 
	(SUPER IMPORTANT as it guarantees that reads and writes are redone when interupted)

	The SA_NOCLDSTOP flag specifies that the SIGCHLD signal should not be delivered when a child process stops 
	(SIGSTOP, SIGTSTP, SIGTTIN, or SIGTTOU). Only being delivered when a child process terminates. 
	(SUPER IMPORTANT as it guarantees a child can't be killed/stopped while doing the brute force)
	*/
	sigaction(SIGCHLD, &sachld, NULL);

    // Calls to create_listening_socket to create the socket and bind it to the port given in argc.
	int server_socket_fd = create_listening_socket(port);
	if (server_socket_fd < 0) {
		// If the socket creation fails, exit the program since we dont have a server
		exit(EXIT_FAILURE);
	}

    printf("Server listening on port %d\n", port);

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

		pid_t pid = fork();
		if (pid < 0) {
			perror("fork");
			close(client_fd);
			continue;
		}

		// When a fork is successful, we can successfully branch from the parent by checking if the pid is 0
	    if (pid == 0) { 
			close(server_socket_fd);
			if(handle_client(client_fd, client_address) < 0){  //handle the client request 
				perror("client");
		//		// exiting inside the child logic will kill only the child itself.
		//		// in this case it means we have failed to recieve/send to the client
				_exit(EXIT_FAILURE);
			}  
			_exit(EXIT_SUCCESS); //exiting inside the child logic will kill only the child itself.
		}
		//at this point, we are back to the parent process (ie the server has handled the client request) 
		// so we can close the client socket (so we can resuse that fd).


		close(client_fd); 
	}

	//Should_EXIT is true, so a signal to kill the server was made, so clean up.
	close(server_socket_fd);
	printf("Server shutting down.\n");
	return EXIT_SUCCESS;

}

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

