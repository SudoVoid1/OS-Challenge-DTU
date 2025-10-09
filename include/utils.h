#ifndef UTILS_H
#define UTILS_H

#include <stdint.h>
#include <sys/types.h>

//Takes in the fd for the client connection, a buffer to STORE the bytes in, the AMOUNT of bytes to read from the client
ssize_t recv_n(int fd, void *buf, size_t n); 

//Takes in the fd for the client connection, a buffer of information TO SEND, the AMOUNT of bytes to send from the client
ssize_t send_n(int fd, const void *buf, size_t n);

// Returns current time in microseconds since epoch (or system start, depending on implementation)
uint64_t get_time_us(void);

#endif 
