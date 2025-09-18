
#include "../include/handleClient.h"
#include "../messages.h"
#include "../include/utils.h"
#include "../include/bruteforce.h"
#include <arpa/inet.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>

typedef struct {
	uint8_t hash[32];
	uint64_t start_be; // big-endian wire
	uint64_t end_be;   // big-endian wire
	uint8_t priority;
} RequestPacket;

/*
This function handles a single client request.

Input:
    - client_fd: file descriptor for the connected client socket
        - A file descriptor is a small, non-negative integer that uniquely identifies a file, socket, or other I/O resource in an operating system
        - When you call a function like socket() to create a new socket, the function returns an int value, which is the file descriptor.
	- client_address: the ip address of the connecting client
		- will be usefull later when mutiple requests are being made in parrell.
*/

int handle_client(int client_fd, struct sockaddr_in client_address) {
	char client_ip[INET_ADDRSTRLEN]; //use defined struct to match ip4 props
	inet_ntop(AF_INET, &client_address.sin_addr, client_ip, sizeof(client_ip));
	printf("Client connected: %s:%d\n", client_ip, ntohs(client_address.sin_port));

	uint8_t request_buf[PACKET_REQUEST_SIZE]; //use defined struct to match request size (49 bytes)
	ssize_t got = recv_n(client_fd, request_buf, PACKET_REQUEST_SIZE); //dump the contents of the request into the buffer for later.

	//Check to see if the request is the correct size or if the network was unable to read the full request
	if (got != PACKET_REQUEST_SIZE) {
		if (got < 0) perror("read_n(request)");
		else fprintf(stderr, "incomplete request: got %zd bytes\n", got);
		close(client_fd);
		printf("Failed to get Client Request, disconnecting client: %s:%d\n", client_ip, ntohs(client_address.sin_port));
		return -1;
	}

	// Debug: print received hash
	printf("##### HANDLE REQUEST #####\n");
    printf("Received request for hash: ");
    for (int i = 0; i < PACKET_HASH_SIZE; i++)
    {
        printf("%02x", request_buf[i]);
    }
    printf("\n");
    // end debug


    // At this point the request_buf is holding all 49 bytes of the request from the client. 
    // Going to populate the buffer into the struc for easier usage.
	RequestPacket req;
	memcpy(req.hash, request_buf + PACKET_REQUEST_HASH_OFFSET, PACKET_HASH_SIZE); // the first 32 bytes are the hash
	memcpy(&req.start_be, request_buf+ PACKET_REQUEST_START_OFFSET, PACKET_START_SIZE); // the next 8 bytes are the start
	memcpy(&req.end_be, request_buf + PACKET_REQUEST_END_OFFSET, PACKET_END_SIZE); // the next 8 bytes are the end
    memcpy(&req.priority,request_buf + PACKET_REQUEST_PRIO_OFFSET, PACKET_PRIORITY_SIZE);  // the last byte is the priority

	// Converts the start and end fields from network byte order (big-endian) 
	// to the host's native byte order. On big-endian systems this does nothing, 
	// but on little-endian systems the bytes will be swapped.
	uint64_t start = be64toh(req.start_be);
	uint64_t end   = be64toh(req.end_be);


	// Debug (print the start,end, priority values)
	printf("Bruteforcing request from: start=%llu end=%llu p=%u\n",
		(unsigned long long)start,
		(unsigned long long)end,
		(unsigned) req.priority
    );

	uint64_t answer = 0;
	int found = bruteforce_hash(start, end, req.hash, &answer);
	(void)found; // if not found, answer stays 0
	uint64_t answer_be = htobe64(answer); // convert the answer to big endian for writing the response

	ssize_t sent = send_n(client_fd, &answer_be, PACKET_RESPONSE_SIZE);
	if (sent != PACKET_RESPONSE_SIZE) { // check to see if the response wrote 8 bytes
		perror("sent_n(response)");
		if (sent < 0) perror("sent_n(request)");
		else fprintf(stderr, "incomplete answer: sent %zd bytes\n", sent);
		close(client_fd);
		printf("Failed to send Client answer, disconnecting client: %s:%d\n", client_ip, ntohs(client_address.sin_port));
		return -2;
	}

	close(client_fd);

	// Debug (see what client is connected)
	// printf("Client disconnected: %s:%d\n", client_ip, ntohs(client_address.sin_port));


	return 0; //succes 
}
