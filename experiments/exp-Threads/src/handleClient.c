
// Own includes
#include "../include/handleClient.h"
#include "../messages.h"
#include "../include/utils.h"
#include "../include/requestPacket.h" // struct for the request packet
#include "../include/priorityQueue.h" 

// Arpa/inet.h is needed for inet_ntop
#include <arpa/inet.h>

// Standard library includes
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <pthread.h>
// For sockaddr_in
#include <unistd.h>

/**
 * @brief 	Handle a client request.
 *
 * This function receives a request from a client,
 * processes it to find the preimage of a given hash using brute force,
 * and sends the result back to the client.
 * So the result is not returned by this function, but sent to the client instead.
 *
 * @param 	client_fd		The file descriptor of the connected client socket
 * @param 	client_address	The address of the connected client
 * @return 	int				Status code indicating success or type of failure
 * @retval 	0 				on success
 * @retval 	-1 				on failure to read the request or if the request is incomplete
 * @retval 	-2 				on failure to send the response or if the response is incomplete
 */
int handle_client(int client_fd, struct sockaddr_in client_address)
{
	// Store client ip in string of length INET_ADDRSTRLEN
	// 		-> INET_ADDRSTRLEN is defined in <netinet/in.h> and is 16 bytes
	// 		-> Enough to hold an IPv4 address in dotted-decimal notation plus null terminator
	char client_ip[INET_ADDRSTRLEN];

	// Convert the client's IP address from binary to text form
	// 		-> inet_ntop converts the address and stores it in client_ip
	// 		-> AF_INET specifies that the address is IPv4
	// 		-> &client_address.sin_addr is a pointer to the binary IP address
	// 		-> sizeof(client_ip) is the size of the buffer to hold the text
	inet_ntop(AF_INET, &client_address.sin_addr, client_ip, sizeof(client_ip));

	// Debug
	//printf("Client connected: %s:%d\n", client_ip, ntohs(client_address.sin_port));

	// Read the request packet from the client

	// Buffer to hold the request packet (length defined in messages.h)
	uint8_t request_buf[PACKET_REQUEST_SIZE];
	// recv_n is a utility function that reads exactly n bytes from a file descriptor
	ssize_t got = recv_n(client_fd, request_buf, PACKET_REQUEST_SIZE);

	// Incorrect number of bytes read
	if (got != PACKET_REQUEST_SIZE)
	{
		// If got < 0, an error occurred during reading
		if (got < 0)
			perror("read_n(request)");
		// If got >= 0, the request was incomplete
		else
			fprintf(stderr, "incomplete request: got %zd bytes\n", got);

		// Close the client socket and return an error code
		close(client_fd);
		printf("Failed to get Client Request, disconnecting client: %s:%d\n", client_ip, ntohs(client_address.sin_port));
		return -1;
	}

	// Debug: print received hash
	// printf("##### HANDLE REQUEST #####\n");
	// printf("Received request for hash: ");
	// for (int i = 0; i < PACKET_HASH_SIZE; i++)
	// {
	// 	printf("%02x", request_buf[i]);
	// }
	// printf("\n");
	// end debug

	// At this point the request_buf is holding all 49 bytes of the request from the client.
	// 		--> we split up the request into its components using a struct
	// 		--> this makes it easier to work with the data

	// Parse the request packet into a RequestPacket struct (defined in include/requestPacket.h)
	RequestPacket req;

	// Copy the fields from the request buffer into the struct
	memcpy(req.hash_be, request_buf + PACKET_REQUEST_HASH_OFFSET, PACKET_HASH_SIZE);	   // the first 32 bytes are the hash
	memcpy(&req.start_be, request_buf + PACKET_REQUEST_START_OFFSET, PACKET_START_SIZE);   // the next 8 bytes are the start
	memcpy(&req.end_be, request_buf + PACKET_REQUEST_END_OFFSET, PACKET_END_SIZE);		   // the next 8 bytes are the end
	memcpy(&req.priority, request_buf + PACKET_REQUEST_PRIO_OFFSET, PACKET_PRIORITY_SIZE); // the last byte is the priority

	// Wrap the parsed request into a QueuedRequest struct
    QueuedRequest* qr = malloc(sizeof(QueuedRequest));
    if (!qr) {
        perror("malloc");
        close(client_fd);
        return -1;
    }

    qr->req = req;
    qr->client_fd = client_fd;

    // Enqueue the request into the priority heap
    insertPriority(qr);
	//Debug to see if heap insert is working
	//printf("Inserted request with priority %d\n", req.priority);

    // Signal worker threads that new work is available
    pthread_cond_signal(&heap_not_empty);

    return 0;
}
