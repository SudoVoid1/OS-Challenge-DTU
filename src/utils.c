#include "../include/utils.h"
#include <errno.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/socket.h>

/*
Helper function to read the request from the client 

Returns the total bytes recieved, caller should check that this is equal to n (49 bytes)
*/ 
ssize_t recv_n(int fd, void *buf, size_t n) {
	unsigned char *p = (unsigned char *)buf;
	size_t total = 0;
	while (total < n) { //ensures that the full request is read (since n should always be 49)
        
        /*
         ssize_t recv(int sockfd, 
                        void buf[size], size_t size, int flags);
        
        The p+total here ensures that on a partial read it will continue to write at the correct possition 
        p - pointer to memory position 0 in the buffer, 
        total - the amount of bytes we have "already" recieved/written

        The n-total here ensures that we dont recieve/write EXTRA bytes to the buffer (overflow)
        n - the total amount of bytes to read (should always be 49 bytes)
        total - the amount of bytes we have "already" recieved/written 
        */
		ssize_t bytes_read = recv(fd, p + total, n - total, 0);
		if (bytes_read == 0) break; //if we recieved zero bytes we can assume the clients done sending information
		if (bytes_read < 0) { if (errno == EINTR) continue; return -1; }
		total += (size_t)bytes_read; // can cast safetly since bytes_read shouldnt be negative at this point
	}
	return (ssize_t) total; //total bytes recieved, caller should check that this is equal to n 
}
/*
Helper function to send the response (answer) to the client 

Args
int fd - The file descriptor
const void *buff - The buffer holding the response (answer) we want to send to the client
size_t n - the total number of bytes we want to send to the client (8 bytes)

Returns the total bytes sent to the client, caller should check that this is equal to n (8 bytes)
*/
ssize_t send_n(int fd, const void *buf, size_t n) {
	const unsigned char *p = (const unsigned char *)buf;
	size_t total = 0;
	while (total < n) { 
		ssize_t bytes_sent = send(fd, p + total, n - total, 0);
		if (bytes_sent < 0) { if (errno == EINTR) continue; return -1; }
		total += (size_t)bytes_sent;
	}
	return (ssize_t)total;
}