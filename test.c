#include "messages.h"

uint64_t little_endian_test(uint64_t value)
{
    // htole64:
    // -> expects a 64-bit integer as input
    // -> returns the value with byte order swapped to little-endian (type: uint64_t)
    return htole64(value);
}
uint64_t big_endian_test(uint64_t value)
{
    return htobe64(value);
}