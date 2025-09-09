#include "../messages.h"
#include <stdio.h>
#include <inttypes.h>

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

void examples()
{
    // EXAMPLE 1

    // our machines are little-endian (Intel/AMD/Apple Silicon)
    // store a 64-bit integer in memory
    uint64_t original_value = 0x0102030405060708;

    uint64_t little_endian_value = htole64(original_value);
    uint64_t big_endian_value = htobe64(original_value);

    // Print in hexadecimal to see the byte order
    printf("Original:          0x%" PRIx64 "\n", original_value);
    printf("Little-Endian:     0x%" PRIx64 "\n", little_endian_value);
    printf("Big-Endian:        0x%" PRIx64 "\n", big_endian_value);

    // EXAMPLE 2

    // Decimal value 42 is stored in memory
    // as a 64-bit UNSIGNED integer:
    //      0x000000000000002A
    // -> on a little endian machine (client), this is stored as:
    //      2A 00 00 00 00 00 00 00
    // -> on a big endian machine (server), this is stored as:
    //      00 00 00 00 00 00 00 2A

    // This time, store a decimal value (42) as a little-endian integer implicitly
    uint64_t original_value2 = 0x2A;

    uint64_t little_endian_value2 = htole64(original_value2);
    uint64_t big_endian_value2 = htobe64(original_value2);

    // Print in hexadecimal to see the byte order
    printf("Original:          0x%" PRIx64 "\n", original_value2);
    printf("Little-Endian:     0x%" PRIx64 "\n", little_endian_value2);
    printf("Big-Endian:        0x%" PRIx64 "\n", big_endian_value2);
}