#ifndef MESSAGES_H
#define MESSAGES_H

#if defined(__linux__)
#include <endian.h>
#elif defined(__APPLE__)
#include <libkern/OSByteOrder.h>
#define htobe64(x) OSSwapHostToBigInt64(x) // takes a 64-bit integer as input and returns the value with byte order swapped to big-endian
#define htole64(x) OSSwapHostToLittleInt64(x)
#define be64toh(x) OSSwapBigToHostInt64(x)
#define le64toh(x) OSSwapLittleToHostInt64(x)
#endif

#include <openssl/sha.h>
#ifndef OPENSSL_API_COMPAT
#define OPENSSL_API_COMPAT 0x10100000L
#endif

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
