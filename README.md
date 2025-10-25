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
├── BruteForceBrigade-milestone.csv # milestone submission
├── Internal-README.md              # internal notes and knowledge base
├── Makefile                        # builds server at repo root
├── README.md                       # the file you are reading now :D
├── server.c                        # main entry point
├── submission.py                   # submission script
│
├── benchmark-clients/              # benchmark client scripts
├── common/                         # from os-challenge-common
│
├── src/                            # implementation files
│   ├── bruteforce.c                # brute-force logic
│   ├── handleClient.c              # per-client connection handling
│   ├── socketSetup.c               # socket setup and management
│   ├── timelog.h                   # timing and logging utilities
│   └── utils.c                     # utility functions
│
├── include/                        # own headers
│   ├── bruteforce.h                # brute-force function declarations
│   ├── handleClient.h              # per-client connection handling function declarations
│   ├── messages.h                  # provided by Xefa
│   ├── requestPacket.h             # request packet structure
│   ├── socketSetup.h               # socket setup and management function declarations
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

## Compiling and Running the production server (main folder)

To compile the production code (in the root directory), navigate to the project root directory, and run:

```bash
make clean
make
```

This will generate an executable named `server`, which you can run with:

```bash
./server <port>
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

## Running the code on Apple Silicon without a VM

Because we make use of `openssl` version `1.1`, which is not available on Apple Silicon via Homebrew, we need to install it manually.
We'll do this using conda.

### Install Conda

You can install Miniconda by following the instructions [here](https://docs.conda.io/en/latest/miniconda.html).

#### Create a new Conda environment

Create a new Conda environment with name (`-n`) `ossl11` and with `openssl` version `1.1` (the `-y` flag automatically confirms the installation):

```bash
conda create -n ossl11 -y openssl=1.1
```

#### Activate the environment

Activate the newly created environment with:

```bash
conda activate ossl11
```

### Running a 'client' request via your local machine

#### Start the server

Navigate to the experiment folder you're working on:

```bash
cd experiments/x-your-experiment
```

Compile the server:

```bash
make clean
make
```

Run on a specific port (see the `client` sript for which port to use):

```bash
./server <port>
```

#### Run the client

Navigate to the `client` folder ...

```bash
cd client
```

... and run your favourite client script, e.g.:

```bash
./run-client-milestone.sh
```

---

**NOTE!**

-   Make sure that OpenSSL 1.1 is correctly installed via conda (see above) and that you have activated the `ossl11` environment before running the client script.
-   Make sure your benchmark script is correctly pointing to the `common` folder.
-   Make sure your benchmark script uses `./locate-openssl.sh` to find the OpenSSL 1.1 library path (see `run-client.sh` and `run-client-milestone.sh` for examples).
-   Make sure the server is running before starting the client script.
-   You should also change the `PORT` variable in the script to match the port you started the server on.

## Experiments

### Running Experiments

See the section [Running a 'client' request on your local machine](#running-a-client-request-via-your-local-machine) above.

**NOTE** because we don't want the background workload of our own Macs to interfere with the experiments, I recommend running the experiments inside the `server` Vagrant VM (on which you cloned this repository) as described in [VMware installation on Apple Silicon](#vmware-installation-on-apple-silicon).

### Timing and logging

The server logs each request's processing time, thread ID, and other relevant information to `server.log` in the experiment's folder **if you enable logging** when running the server.

To enable this logging, pass the optional string `log` as a second argument when starting the server, e.g.:

```bash
./server <port> log
```

**IMPORTANT**: have a look at `experiments/1-baseline/server.c` and investigate how logging is done:

-   `server.c` opens `server.log` in write mode (`"w"`) in the `main` function before starting to accept connections.
-   Each time a request is processed, the relevant information is appended to the log file using `timelog.h`.
-   Please ensure that your experiment implementations also log relevant information to `server.log` in their respective folders.
-   Please iterate upon the existing logging mechanism to include any **additional data** you deem necessary for your experiments.

### Experiment 1: _Baseline performance_

<details>

<summary>Details</summary>

| Description  | Value   |
| ------------ | ------- |
| Conducted by | Vincent |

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
