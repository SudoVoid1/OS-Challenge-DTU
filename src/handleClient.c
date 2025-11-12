
// Own includes
#include "../include/handleClient.h"
#include "../include/utils.h"
#include "../include/bruteforce.h"
#include "../include/requestPacket.h" // struct for the request packet
#include "../include/handleRequest.h"
#include "../include/messages.h"
#include "../include/queue.h"

// Timing and logging utilities
#include "../include/timelog.h"
// Global log file handle (opened in main)
extern FILE *g_logf;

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
int handle_client(int client_fd, struct sockaddr_in client_address){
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
	// printf("Client connected: %s:%d\n", client_ip, ntohs(client_address.sin_port));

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

	// Converts the start, end fields
	//		from network byte order (big-endian)
	// 		to the HOST's native byte order (which may be little-endian)
	uint64_t start = be64toh(req.start_be);
	uint64_t end = be64toh(req.end_be);

	//! Note that req.hash is of type uint8_t[32]
	// 	-> it is just an array of bytes, so no endianness conversion is needed
	// 	-> the hash is always treated as a byte array

	// Debug (print the start, end, priority values)
	// printf("Bruteforcing request from: start=%llu end=%llu p=%u\n",
	// 	   (unsigned long long)start,
	// 	   (unsigned long long)end,
	// 	   (unsigned)req.priority);

	// Unsigned 64-bit integer to hold the answer
	// 		(found preimage that was used to generate the SHA-256 hash)
	uint64_t answer = 0;

	// Call the bruteforce function to find the preimage
	// 		-> this function is defined in bruteforce.c
	// 		-> it returns 1 if found, 0 if not found
	// 		-> if found, the preimage is stored in 'answer'
	//			in host byte order
	// 		-> if not found, 'answer' remains 0
	// Measure request handling time around the compute-heavy section
	uint64_t t_start = now_ns();
	int found = bruteforce_hash(start, end, req.hash_be, &answer);
	uint64_t t_end = now_ns();

	// Log: thread id, priority, start_ns, end_ns, duration, answer
	log_request(g_logf, answer, req.priority, t_start, t_end);

	// If not found, answer stays 0.
	// We don't really need found for anything else, so we can just ignore it.
	(void)found;

	// Send the response back to the client
	// 		-> the response is the 8-byte preimage (or 0 if not found)
	// 		-> it must be sent in big-endian format

	// Convert the answer from host endianness
	//	to big-endian (network-order) format
	uint64_t answer_be = htobe64(answer);

	// Send n bytes to the client
	//		-> send_n is a utility function defined in utils.c
	//		-> it ensures that exactly n bytes (=PACKET_RESPONSE_SIZE) are sent
	//		-> it returns the number of bytes sent, or -1 on error
	ssize_t sent = send_n(client_fd, &answer_be, PACKET_RESPONSE_SIZE);
	
	// Number of bytes sent is not correct
	if (sent != PACKET_RESPONSE_SIZE)
	{
		// If sent < 0, an error occurred during sending
		if (sent < 0)
			perror("sent_n(response)");
		// If sent >= 0, the response was incomplete
		else
			fprintf(stderr, "incomplete answer: sent %zd bytes\n instead of %d\n", sent, PACKET_RESPONSE_SIZE);

		// Close the client socket and return an error code
		close(client_fd);
		printf("Failed to send Client answer, disconnecting client: %s:%d\n", client_ip, ntohs(client_address.sin_port));
		return -2;
	}

	close(client_fd);
	return 0; // success
}

/**
 * @brief 	Handles a client request.
 *
 * This function receives a request from a queue, has a thread
 * process it to find the preimage of a given hash using brute force,
 * and sends the result back to the client.
 * So the result is not returned by this function, but sent to the client instead.
 *
 * @param 	ClientRequestData 	A struct that holds the fd and request data a clients request
 * @return 	void	
 */
void handleClientThreadTask(void *data){
	ClientRequestData* d = (ClientRequestData*) data;
	int client_fd = d->client_fd;
	uint8_t* requestBuff = d->requestBuff;

	RequestPacket req;

	// Copy the fields from the request buffer into the struct
	memcpy(req.hash_be, requestBuff + PACKET_REQUEST_HASH_OFFSET, PACKET_HASH_SIZE);	   // the first 32 bytes are the hash
	memcpy(&req.start_be, requestBuff + PACKET_REQUEST_START_OFFSET, PACKET_START_SIZE);   // the next 8 bytes are the start
	memcpy(&req.end_be, requestBuff + PACKET_REQUEST_END_OFFSET, PACKET_END_SIZE);		   // the next 8 bytes are the end
	memcpy(&req.priority, requestBuff + PACKET_REQUEST_PRIO_OFFSET, PACKET_PRIORITY_SIZE); // the last byte is the priority

	// Converts the start, end fields
	//		from network byte order (big-endian)
	// 		to the HOST's native byte order (which may be little-endian)
	uint64_t start = be64toh(req.start_be);
	uint64_t end = be64toh(req.end_be);

	//! Note that req.hash is of type uint8_t[32]
	// 	-> it is just an array of bytes, so no endianness conversion is needed
	// 	-> the hash is always treated as a byte array

	// Debug (print the start, end, priority values)
	// printf("Bruteforcing request from: start=%llu end=%llu p=%u\n",
	// 	   (unsigned long long)start,
	// 	   (unsigned long long)end,
	// 	   (unsigned)req.priority);

	// Unsigned 64-bit integer to hold the answer
	// 		(found preimage that was used to generate the SHA-256 hash)
	uint64_t answer = 0;

	// Call the bruteforce function to find the preimage
	// 		-> this function is defined in bruteforce.c
	// 		-> it returns 1 if found, 0 if not found
	// 		-> if found, the preimage is stored in 'answer'
	//			in host byte order
	// 		-> if not found, 'answer' remains 0
	// Measure request handling time around the compute-heavy section
	uint64_t t_start = now_ns();
	int found = bruteforce_hash(start, end, req.hash_be, &answer);
	uint64_t t_end = now_ns();

	// Log: thread id, priority, start_ns, end_ns, duration, answer
	log_request(g_logf, answer, req.priority, t_start, t_end);

	// If not found, answer stays 0.
	// We don't really need found for anything else, so we can just ignore it.
	(void)found;

	// Send the response back to the client
	// 		-> the response is the 8-byte preimage (or 0 if not found)
	// 		-> it must be sent in big-endian format

	// Convert the answer from host endianness
	//	to big-endian (network-order) format
	uint64_t answer_be = htobe64(answer);

	// Send n bytes to the client
	//		-> send_n is a utility function defined in utils.c
	//		-> it ensures that exactly n bytes (=PACKET_RESPONSE_SIZE) are sent
	//		-> it returns the number of bytes sent, or -1 on error
	ssize_t sent = send_n(client_fd, &answer_be, PACKET_RESPONSE_SIZE);
	
	// Number of bytes sent is not correct
	if (sent != PACKET_RESPONSE_SIZE)
	{
		// If sent < 0, an error occurred during sending
		if (sent < 0)
			perror("sent_n(response)");
		// If sent >= 0, the response was incomplete
		else
			fprintf(stderr, "incomplete answer: sent %zd bytes\n instead of %d\n", sent, PACKET_RESPONSE_SIZE);

		free(d);
		printf("Failed to send Client answer, disconnecting client\n");
		close(client_fd);
	}

	close(client_fd);
	free(d);
	return;

}

/**
 * @brief Handlees a client request and sets up the dispatcher task.
 *
 * This function is invoked by a thread to handle a client request. The function extracts the
 * requested parameters (hash, start, end, and priority), inits a shared BruteForceRequest struct to hold
 * coordination state, and wraps it in a BruteForceData struct to be used by the dispatcher function. 
 *
 * @param void* data 	A generic pointer to a ClientRequestData struct containing the client's fd and request.
 * @return void
 */
void handleClientThreadTasks(void *data) {
	ClientRequestData* d = (ClientRequestData*) data;
	int client_fd = d->client_fd;
	uint8_t* requestBuff = d->requestBuff;
	
	// Parse request fields from buffer
	RequestPacket req;
	memcpy(req.hash_be, requestBuff + PACKET_REQUEST_HASH_OFFSET, PACKET_HASH_SIZE);
	memcpy(&req.start_be, requestBuff + PACKET_REQUEST_START_OFFSET, PACKET_START_SIZE);
	memcpy(&req.end_be, requestBuff + PACKET_REQUEST_END_OFFSET, PACKET_END_SIZE);
	memcpy(&req.priority, requestBuff + PACKET_REQUEST_PRIO_OFFSET, PACKET_PRIORITY_SIZE);
	
	uint64_t start = be64toh(req.start_be);
	uint64_t end = be64toh(req.end_be);
	
	// Allocate and initialize shared request state
	BruteForceRequest* request = malloc(sizeof(BruteForceRequest));
	if (!request) {
		close(client_fd);
		free(d);
		return;
	}
	// Setup the shared request that all chunks will be based on
	pthread_mutex_init(&request->lock, NULL);
	memcpy(request->hash, req.hash_be, SHA256_DIGEST_LENGTH);
	request->start = start;
	request->end = end;
	request->priority = req.priority;
	request->client_fd = client_fd;
	request->answer = 0;
	atomic_store(&request->found, 0);
	request->active = 1;
	
	// Wrap request in dispatcher data
	BruteForceData* dispatcherData = malloc(sizeof(BruteForceData));
	if (!dispatcherData) {
		pthread_mutex_destroy(&request->lock);
		free(request);
		close(client_fd);
		free(d);
		return;
	}
	
	dispatcherData->current = start;
	dispatcherData->end = end;
	dispatcherData->chunkSize = CHUNKSIZE;
	dispatcherData->request = request;
	
	ThreadTask dispatcher = {
		.type = BRUTEFORCE_TASK,
		.priority = req.priority,
		.execute = bruteForceDispatcher,
		.data = dispatcherData,
		.resumable = 0
	};
	
	enqueueTask(dispatcher);

	free(d);  // ClientRequestData is no longer needed (since the req is handled)
}
