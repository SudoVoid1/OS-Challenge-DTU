#ifndef REQUESTPACKET_H
#define REQUESTPACKET_H
#include "common.h"

// Define the size of each field in the request packet
typedef struct
{
	uint8_t     hash_be[32];    // big-endian
	uint64_t    start_be;       // big-endian
	uint64_t    end_be;         // big-endian
	uint8_t     priority;       // no endianness, single byte!
} RequestPacket;

// Define packet constants
#ifndef SHA256_DIGEST_LENGTH
#define SHA256_DIGEST_LENGTH 32
#endif

#define PACKET_REQUEST_SIZE (SHA256_DIGEST_LENGTH + 8 + 8 + 1)
#define PACKET_REQUEST_HASH_OFFSET 0
#define PACKET_REQUEST_START_OFFSET (SHA256_DIGEST_LENGTH)
#define PACKET_REQUEST_END_OFFSET (SHA256_DIGEST_LENGTH + 8)
#define PACKET_REQUEST_PRIO_OFFSET (SHA256_DIGEST_LENGTH + 8 + 8)

#define PACKET_RESPONSE_SIZE 8
#define PACKET_RESPONSE_ANSWER_OFFSET 0

// own
#define PACKET_HASH_SIZE 32
#define PACKET_START_SIZE 8
#define PACKET_END_SIZE 8
#define PACKET_PRIORITY_SIZE 1

#endif