#include <stdio.h>
#include <stdint.h>

int main()
{

    // EXAMPLE 1

    // our machines are little-endian (Intel/AMD/Apple Silicon)
    // store a 64-bit integer in memory
    uint64_t original_value = 0x0102030405060708;

    uint64_t little_endian_value = little_endian_test(original_value);
    uint64_t big_endian_value = big_endian_test(original_value);

    // Print in hexadecimal to see the byte order
    printf("Original:          0x%llx\n", original_value);
    printf("Little-Endian:     0x%llx\n", little_endian_value);
    printf("Big-Endian:        0x%llx\n", big_endian_value);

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

    uint64_t little_endian_value2 = little_endian_test(original_value2);
    uint64_t big_endian_value2 = big_endian_test(little_endian_value);

    // Print in hexadecimal to see the byte order
    printf("Original:          0x%llx\n", original_value2);
    printf("Little-Endian:     0x%llx\n", little_endian_value2);
    printf("Big-Endian:        0x%llx\n", big_endian_value2);

    // Exit code 0
    return 0;
}