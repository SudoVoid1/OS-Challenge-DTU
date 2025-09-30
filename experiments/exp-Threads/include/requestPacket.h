#pragma once // this makes sure this file is only included once
#include <stdint.h>

// Define the size of each field in the request packet
typedef struct
{
	uint8_t     hash_be[32];    // big-endian
	uint64_t    start_be;       // big-endian
	uint64_t    end_be;         // big-endian
	uint8_t     priority;       // no endianness, single byte!
} RequestPacket;