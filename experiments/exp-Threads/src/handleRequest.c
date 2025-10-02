#include "../include/bruteforce.h"
#include "../messages.h"
#include "../include/utils.h"
#include "../include/handleRequest.h"
#include <stdio.h>
#include <errno.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <inttypes.h>
#include "../include/worker.h"

int process_request(QueuedRequest* qr) {
    // Converts the start, end fields
	//		from network byte order (big-endian)
	// 		to the HOST's native byte order (which may be little-endian)
    uint64_t start = be64toh(qr->req.start_be);
	uint64_t end = be64toh(qr->req.end_be);

	//! Note that req.hash is of type uint8_t[32]
	// 	-> it is just an array of bytes, so no endianness conversion is needed
	// 	-> the hash is always treated as a byte array

	// Debug (print the start, end, priority values)
	// printf("Bruteforcing request from: start=%llu end=%llu p=%u\n",
	// 	   (unsigned long long)start,
	// 	   (unsigned long long)end,
	// 	   (unsigned)qr->req.priority);

	// Unsigned 64-bit integer to hold the answer
	// 		(found preimage that was used to generate the SHA-256 hash)
	uint64_t answer = 0;

	// Call the bruteforce function to find the preimage
	// 		-> this function is defined in bruteforce.c
	// 		-> it returns 1 if found, 0 if not found
	// 		-> if found, the preimage is stored in 'answer'
	//			in host byte order
	// 		-> if not found, 'answer' remains 0
	int found = bruteforce_hash(start, end, qr->req.hash_be, &answer);

	// If not found, answer stays 0.
	// We don't really need found for anything else, so we can just ignore it.
	(void)found;

	// Send the response back to the client
	// 		-> the response is the 8-byte preimage (or 0 if not found)
	// 		-> it must be sent in big-endian format

	// Convert the answer from host endianness
	//	to big-endian (network-order) format
	uint64_t answer_be = htobe64(answer);

	printf("Answer Found (BE): %" PRIu64 "\n", answer_be);

	// // Send n bytes to the client
	// //		-> send_n is a utility function defined in utils.c
	// //		-> it ensures that exactly n bytes (=PACKET_RESPONSE_SIZE) are sent
	// //		-> it returns the number of bytes sent, or -1 on error
	// ssize_t sent = send_n(qr->client_fd, &answer_be, PACKET_RESPONSE_SIZE);

	// // Number of bytes sent is not correct
	// if (sent != PACKET_RESPONSE_SIZE)
	// {
	// 	// If sent < 0, an error occurred during sending
	// 	if (sent < 0)
	// 		perror("sent_n(response)");
	// 	// If sent >= 0, the response was incomplete
	// 	else
	// 		fprintf(stderr, "incomplete answer: sent %zd bytes\n instead of %d\n", sent, PACKET_RESPONSE_SIZE);

	// 	// Close the client socket and return an error code
	// 	close(qr->client_fd);
	// 	printf("Failed to send Client answer, disconnecting client\n");
	// 	return -2;
	// }
    // close(qr->client_fd);
    // free(qr);
	qr->answer_BE = htobe64(answer);
	qr->ready = 1;

	pthread_mutex_lock(&completed_mutex);
	if (completed_count < MAX_COMPLETED) {
		completed_requests[completed_count++] = qr;
		printf("Pushed completed request for client_fd %d\n", qr->client_fd);
	} else {
		printf("To Many Completed Requests\n");
	}
	pthread_mutex_unlock(&completed_mutex); 
    return 0;
}