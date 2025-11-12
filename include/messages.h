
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

#endif
