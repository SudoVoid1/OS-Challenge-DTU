# OS Challenge - BruteForceBrigade

## Dependencies

### SSL

-   **Linux**: Install OpenSSL development libraries using your package manager. For example, on Debian-based systems, run:
    ```bash
    sudo apt-get install libssl-dev
    ```
-   **macOS**: Install OpenSSL via Homebrew:
    ```bash
    brew install openssl
    ```

## Building the project

There is a Makefile provided for building the project. To compile the code, run:

```bash
make
```

This will generate an executable named `server`, which you can run with:

```bash
./server <port>
```

## Comments

### Endianness

Denote:

-   MSB = _Most Significant <u>Byte</u>_ (the "big end")
-   LSB = _Least Significant <u>Byte</u>_ (the "little end").

We use the following 4-byte (32-bit) hexadecimal number as an example: `0x87654321`:

| MSB  |      |      | LSB  |
| ---- | ---- | ---- | ---- |
| 0x87 | 0x65 | 0x43 | 0x21 |

Depending on which byte (the MSB or the LSB) is stored at the **<u>lowest</u>** memory address, we distinguish between Big Endian and Little Endian systems.

#### Big Endian

-   The **<u>M</u>SB** is stored at the lowest memory address.
-   **Network Order**: the standard byte order for network protocols is Big Endian.

| Address | Value                  |
| ------- | ---------------------- |
| 0x00    | **0x87** (=<u>M</u>SB) |
| 0x01    | 0x65                   |
| 0x02    | 0x43                   |
| 0x03    | 0x21                   |

So, the bytes are stored in memory as: `87 65 43 21`

#### Little Endian

-   The **<u>L</u>SB** is stored at the lowest memory address.
-   **Clients**: Most modern systems (like x86 and ARM) use Little Endian.

| Address | Value                  |
| ------- | ---------------------- |
| 0x00    | **0x21** (=<u>L</u>SB) |
| 0x01    | 0x43                   |
| 0x02    | 0x65                   |
| 0x03    | 0x87                   |

So, the bytes are stored in memory as: `21 43 65 87`

### Datatypes

-   `htole64` and `htobe64` expect a **64-bit unsigned integer** as input and return a 64-bit unsigned integer.
-   The standard C type for a 64-bit unsigned integer is `uint64_t` (defined in `<stdint.h>`).

### Function explanation

-   `htobe64` (Host to Big-Endian):\
    This function converts a 64-bit integer from the host's native byte order to a big-endian representation. If the host is already big-endian, the function does nothing. If the host is little-endian, it reverses the order of the bytes.
-   `htole64` (Host to Little-Endian):\
    This function converts a 64-bit integer from the host's native byte order to a little-endian representation. If the host is already little-endian (like most modern computers), the function does nothing. If the host is big-endian, it reverses the byte order.
-   `be64toh` (Big-Endian to Host):\
    This function performs the reverse operation of htobe64. It converts a 64-bit integer from a big-endian representation to the host's native byte order. This is useful when reading data from a network stream or file that is known to be in big-endian format.
-   `le64toh` (Little-Endian to Host):\
    This function performs the reverse of htole64. It converts a 64-bit integer from a little-endian representation to the host's native byte order. This is commonly used when reading data from files created on a little-endian machine.
