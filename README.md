# OS Challenge - Brute Force Brigade

## Introduction to the OS Challenge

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
├── .gitignore                      # ignore build artifacts
├── bruteforcebrigade.csv           # team information
├── Internal-README.md              # internal notes and knowledge base
├── Makefile                        # builds server at repo root
├── messages.h                      # provided header from os-challenge-common
├── README.md                       # the file you are reading now :D
├── server.c                        # main entry point
│
├── src/                            # implementation files
│   ├── bruteforce.c                # brute-force logic
│   ├── handleClient.c              # per-client connection handling
│   ├── socketSetup.c               # socket setup and management
│   └── utils.c                     # utility functions
│
├── include/                        # own headers
│   ├── requestPacket.h             # request packet structures
│   ├── bruteforce.h                # brute-force function declarations
│   ├── handleClient.h              # per-client connection handling function declarations
│   ├── socketSetup.h               # socket setup function declarations
│   └── utils.h                     # utility function declarations
│
├── experiments/                    # each experiment has its own folder
│   ├── 1-baseline/
│   │   └── ...                     # To be completed.
│   ├── 2-caching/
│   │   └── ...                     # To be completed.
│   ├── 3-multiprocess/
│   │   └── ...                     # To be completed.
│   ├── 4-multithreading/
│   │   └── ...                     # To be completed.
│   ├── 5-priority/
│   │   └── ...                     # To be completed.
│   ├── 6-producer-consumer/
│   │   └── ...                     # To be completed.
│   └── 7-multiprocessor/
│       └── ...                     # To be completed.
│
└── images/                         # images for README.md
```

## VMware installation on Apple Silicon

### Installing Rosetta

Rosetta is needed in order to run x86_64 applications on Apple Silicon:

```bash
/usr/sbin/softwareupdate --install-rosetta --agree-to-license
```

### Installing Vagrant

```bash
brew install vagrant
```

### Installing VMWare Fusion 13

VMWare Fusion _Player_ is discontinued, use _Pro_ instead.

Click [here](https://support.broadcom.com/group/ecx/productdownloads?subfamily=VMware%20Fusion&freeDownloads=true) to download.

### Installing VMWare Utility

There are two steps to install the VMWare Utility.

```bash
brew install --cask vagrant-vmware-utility
```

```bash
vagrant plugin install vagrant-vmware-desktop
```

### Running Vagrant

Inside the `common/arm64` folder, run:

```bash
vagrant up
```

Now the VM should open automatically in VMWare Fusion. **Don't close it**, but also don't continue working in the VM window.\
Instead, connect to it via **your own terminal** (so that you can copy-paste stuff).

First, list all running VMs:

```bash
vagrant global-status
```

Now, copy the ID of both the `client` and `server` VM, and connect to them (in two separate terminal windows) via:

```bash
vagrant ssh <id>
```

### Cloning the repository on your VM

Create an SSH key on your VM (doing it via your own terminal though (see above)):

```bash
ssh-keygen
```

Now just accept the default destination and continue without passkey for ease.

```bash
cat ~/.ssh/id_rsa.pub
```

Add the key to your GitHub/GitLab account and then clone the repository:

```bash
git clone <repository-url>
```

## Compiling and Running

To compile the code, navigate to the project root directory, and run:

```bash
make clean
make
```

This will generate an executable named `server`, which you can run with:

```bash
./server <port>
```

## Experiments

Work in progress.

### Experiment 1: _Multiple processes vs Multiple threads_

<details>

<summary>Details</summary>

| Description  | Value      |
| ------------ | ---------- |
| Conducted by | name       |
| Date         | YYYY-MM-DD |

</details>

### Experiment 2: _Caching_

In this experiment, we investigate the impact of caching previously computed hashes to speed up the brute-force search process.

<details>

<summary>Details</summary>

| Description  | Value |
| ------------ | ----- |
| Conducted by | Lucas |
| Date         | ...   |

</details>

### Experiment 3: _Multiprocess_

In this experiment, we explore the use of multiple processes to handle concurrent client requests and improve server performance.

<details>

<summary>Details</summary>

| Description  | Value   |
| ------------ | ------- |
| Conducted by | Vincent |
| Date         | ...     |

</details>

### Experiment 4: _Multithreading_

In this experiment, we investigate the use of multithreading to handle concurrent client requests and improve server performance.

<details>

<summary>Details</summary>

| Description  | Value |
| ------------ | ----- |
| Conducted by | ...   |
| Date         | ...   |

</details>

### Experiment 5: _Priority Scheduling_

In this experiment, we explore the implementation of priority scheduling to manage client requests based on their assigned priority levels.

<details>

<summary>Details</summary>

| Description  | Value |
| ------------ | ----- |
| Conducted by | ...   |
| Date         | ...   |

</details>

### Experiment 6: _Producer-Consumer Model_

In this experiment, we implement a producer-consumer model to efficiently manage client requests and improve server performance.

<details>
<summary>Details</summary>
| Description  | Value |
| ------------ | ----- |
| Conducted by | ...   |
| Date         | ...   |
</details>

### Experiment 7: _Multiprocessor Utilization_

In this experiment, we investigate the utilization of multiple processors to improve server performance and handle concurrent client requests more efficiently.

<details>
<summary>Details</summary>
| Description  | Value |
| ------------ | ----- |
| Conducted by | ...   |
| Date         | ...   |
</details>
