#include "../include/utils.h"
#include <errno.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/time.h>

/**
 * @brief Read exactly n bytes from a file descriptor.
 *
 * @param 	fd 		The file descriptor to read from.
 * @param 	buf	 	The buffer to store the read data.
 * @param 	n 		The number of bytes to read.
 * @return 	ssize_t The total number of bytes read, or -1 on error.
 * @retval 	-1 		If an error occurs during reading.
 *
 * @note 	The caller should check that the returned value is equal to n!!
 * 			If the return value is less than n, it indicates EOF (connection closed by the other side).
 */
ssize_t recv_n(int fd, void *buf, size_t n)
{
	// Cast the buffer to an unsigned char pointer for byte-wise operations
	unsigned char *p = (unsigned char *)buf;

	// Total bytes read so far
	size_t total = 0;

	// Read n bytes in a loop
	while (total < n)
	{
		/*
		The p+total here ensures that on a partial read ,
		it will continue to write at the correct possition.
			-> p 		pointer to memory position 0 in the buffer,
			-> total 	the amount of bytes we have "already" recieved/written

		The n-total here ensures that we dont recieve/write
		EXTRA bytes to the buffer (overflow)
			-> n 		the total amount of bytes to read (should always be 49 bytes)
			-> total	the amount of bytes we have "already" recieved/written
		*/

		// Recv up to n-total bytes from the file descriptor
		// and store them in the buffer starting at p+total

		// recv takes 4 arguments:
		// 		1. the file descriptor to read from (fd)
		// 		2. a pointer to the buffer to store the read data (p + total)
		// 		3. the maximum number of bytes to read (n - total)
		// 		4. flags (0 means no special options)
		//
		// It returns the number of bytes read,
		//	0 on EOF, or -1 on error
		ssize_t bytes_read = recv(fd, p + total, n - total, 0);

		// 0 means EOF, connection closed by the other side
		if (bytes_read == 0)
			// client done sending data, exit the loop
			break;

		// An error occurred during reading
		if (bytes_read < 0)
		{
			// If the error was due to an interrupt, try again
			if (errno == EINTR)
				continue;
			return -1;
		}

		// Update the total bytes read
		// Can cast safely since bytes_read shouldnt be negative at this point
		total += (size_t)bytes_read;
	}

	// Total bytes received,
	// caller should check that this is equal to n
	return (ssize_t)total;
}

/**
 * @brief 	Send exactly n bytes to a file descriptor.
 *
 * @param 	fd 			The file descriptor to send to.
 * @param 	buf	 		The buffer containing the data to send.
 * @param 	n 			The number of bytes to send.
 * @return 	ssize_t 	The total number of bytes sent, or -1 on error.
 * @retval 	-1 			If an error occurs during sending.
 *
 * @note 	The caller should check that the returned value is equal to n!!
 * 			If the return value is less than n, it indicates an error in sending all data.
 */
ssize_t send_n(int fd, const void *buf, size_t n)
{
	// Cast the buffer to a const unsigned char pointer for byte-wise operations
	const unsigned char *p = (const unsigned char *)buf;

	// Total bytes sent so far
	size_t total = 0;

	// Send n bytes in a loop
	while (total < n)
	{
		// Send up to n-total bytes to the file descriptor
		// from the buffer starting at p+total
		ssize_t bytes_sent = send(fd, p + total, n - total, 0);

		// An error occurred during sending
		if (bytes_sent < 0)
		{
			// If the error was due to an interrupt, try again
			if (errno == EINTR)
				continue;
			return -1;
		}

		// Update the total bytes sent
		total += (size_t)bytes_sent;
	}

	// Total bytes sent,
	// caller should check that this is equal to n!!
	return (ssize_t)total;
}

uint64_t get_time_us(void)
{
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (uint64_t)tv.tv_sec * 1000000ULL + (uint64_t)tv.tv_usec;
}

void timer_start(RequestTimer *timer)
{
    timer->start_time_us = get_time_us(); }

void timer_end(RequestTimer *timer)
{
    timer->end_time_us = get_time_us();
    timer->latency_us = timer->end_time_us - timer->start_time_us; }

uint64_t timer_get_latency_us(const RequestTimer *timer)
{
    return timer->latency_us; }