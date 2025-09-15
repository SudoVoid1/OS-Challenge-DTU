# OS Challenge - Brute Force Brigade

This is the final `README.md` file.\
Place any internal notes in `Internal-README.md`.

> "In the README.md file, you will briefly present your
> experiments and the final solution. Also, describe the folder structure and branch structure, making sure that
> it is clear where the reader can find what. For the final report convert the README.md into a pdf file and submit it
> on DTU Learn."

## Introduction to the Project

### Goal

The goal of this assignment is to implement a server that can **reverse cryptographic hashes** through **brute-force** search within a specified range.

Normally, cryptographic hash functions such as _SHA-256_ are designed to be **one-way**: they map any input to a fixed-size output (a 256-bit hash) in a deterministic but practically irreversible way. The only viable method to recover the original input from a hash is to try every possible input until a match is found.

### Hash details

The server must accept client **requests** that contain:

-   A SHA-256 hash to reverse
    -   The hash is provided as a 32-byte array.
    -   The input that produced this hash is guaranteed to be a **64-bit unsigned integer**
-   A `start` and `end` value, which define the search interval for possible inputs, i.e. $[\text{start}, \text{end})$.
    -   This limits the brute-force search to a manageable subset of the full 64-bit space
    -   Without this, we would need to search from `0x0` to `0xFFFFFFFFFFFFFFFF`, giving us $2^{64}$ possible values - over 18 quintillion possibilities!
-   A `priority` level for the request.

### Server Requirements

The server must:

-   Correctly implement the protocol defined in the [assignment](assignment/os-challenge-doc.pdf).
-   Communicate using **TCP** sockets, where each connection represents one reverse hashing request.
-   Respond with exactly an **8-byte message** containing the discovered (64-bit unsigned integer) input.
-   Handle multiple **concurrent** client connections efficiently.
-   Carefully manage **byte order** conversions:
    -   All packet fields in transit use big-endian (network order)
    -   The 64-bit integers used to generate hashes are little-endian.
    -   To handle this correctly, conversion functions such as `htobe64`, `htole64`, `be64toh`, and `le64toh` are required.

## Project Structure

```
os-challenge-bruteforcebrigade/
│
├── Makefile            # builds server at repo root
├── server.c            # main entry point
├── messages.h          # from os-challenge-common
│
├── src/                # implementation files
│   ├── ...
│   ├── ...
│   └── ...
│
├── include/            # own headers
│   ├── [...].h
│   ├── [...].h
│   └── [...].h
│
├── experiments/        # each experiment has its own folder
│   ├── exp1_threads/
│   │   └── ...
│   └── exp2_epoll/
│       └── ...
│
├── scripts/            # convenience scripts
│   ├── run.sh
│   └── [...].sh
│
└── README.md           # the file you are reading now
```

## Building

To compile the code, run:

```bash
make
```

This will generate an executable named `server`, which you can run with:

```bash
./server <port>
```

## Experiments

TODO

### Experiment 1: _xxx_

<details>

<summary>Details</summary>

| Description  | Value      |
| ------------ | ---------- |
| Conducted by | name       |
| Date         | YYYY-MM-DD |

</details>

### Experiment 2: _xxx_

### ...
