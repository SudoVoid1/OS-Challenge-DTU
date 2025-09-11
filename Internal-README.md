# OS Challenge - BruteForceBrigade

This is our internal README file to get started.

## Getting started

Follow the Mac/Windows instructions in the professor's file to install Vagrant and VMWare Fusion first. Then, proceed below.

### Run the Vagrant VM

Inside the `arm64` or `x86` folder, run:

```bash
vagrant up
```

Now the VM should open automatically in VMWare Fusion. **Don't close it**, but also don't continue working in the VM window.\
Instead, connect to it via **your own terminal** (so that you can copy-paste stuff).

See all running Vagrant VMs with:

```bash
vagrant global-status
```

Connect to the VM with:

```bash
vagrant ssh <id>
```

### Cloning the repository

Create an SSH key on your VM.

```bash
ssh-keygen
```

Now just accept the default destination and choose no passkey for ease of use (otherwise you have to enter a passkey every time you do `git pull`). Afterwards, print the public key:

```bash
cat ~/.ssh/id_rsa.pub
```

Add the key to your GitLab account and then clone the repository:

```bash
git clone <repository-url>
```

### Before you start coding

I recommend:

-   watching the 2 video lectures on C programming
-   watching the video lecture on TCP/IP to get a good understanding of the internet protocols

### Making a basic TCP server

Follow [this guide](https://www.tutorialspoint.com/unix_sockets/index.htm) to create a basic TCP server. I've already put some code in `server.c` that accepts a connection, reads the data sent by the `client` VM and sends a (placeholder `69`) response back.

### Creating a TCP connection

Start both VMs: for that, run `vagrant up` from the `common` folder where you created the VMs.

---

#### Server (our implementation)

Connect to `server` from your host machine with:

```bash
vagrant ssh server
```

Then, make sure the code is up to date and compiled, after which you can start the server:

```bash
vagrant@server: cd os-challenge-common
vagrant@server: git pull                    # pull latest changes
vagrant@server: make clean
vagrant@server: make                        # compile code
vagrant@server: cd arm64/bin/linux
vagrant@server: ./server <port>             # start server
```

---

#### Client (provided implementation)

Connect to `client` from your host machine with:

```bash
vagrant ssh <id>
```

Then, inside the VM, navigate to the `arm64/bin/linux` folder inside `os-challenge-common` and create a request to `server`:

```bash
vagrant@client:~/os-challenge-common/arm64/bin/linux$ ./client <hostname> <port> <seed> <total> <start> <difficulty> <rep> <delay> <lambda>
```

For example:

```bash
vagrant@client:~/os-challenge-common/arm64/bin/linux$ ./client localhost 100  3 1 3 50 100 0

**********************************
DTU - OS Challenge - Client v0.20
**********************************
Total requests: 3
Start: 1
Difficulty: 3
Repetition probability (%): 50
Request delay (us): 100
Priority disabled
```

If the `server.c` code is running correctly, you should see that the `client` correctly connects to the `server` on socket `<port>`.

## Workflow

### General

1. **Clone this repository** on your local machine
2. Develop in `src/` with headers in `include/`
3. Test compilation with `make`
4. Sync repo to the VM:
    - Open VM (`server`)
    - Navigate to the repo folder `os-challenge-bruteforcebrigade`
    - Pull the latest changes:
        ```bash
        git pull
        ```
5. Compile on the VM:
    ```bash
    make clean
    make
    ```
6. Run on the VM
7. Create request from the `client`
    - Similar booting process as above (`ssh <id>`, `cd ...`, `git pull`, `make clean`, `make`)
    - Navigate to `os-challenge-common/arm64/bin/linux`
    - Run `./client` with the appropriate parameters

---

### Experiments

```
experiments/
 ├── exp-threads/
 │   ├── Makefile
 │   └── server.c
 ├── exp-multiprocess/
 │   ├── Makefile
 │   └── server.c
 └── exp-.../
     ├── Makefile
     └── server.c
```

1. Create a new folder in `experiments/` for each experiment to store related files
2. Commit and push your changes to the respective branch
3. Merge the experiment branches into `main` after completing each experiment
4. Document your experiments in the `README.md` file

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

## Knowledge Base

Here, you can find some useful concepts that might help you during the challenge.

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

Check the [Wikipedia page](https://en.wikipedia.org/wiki/C_data_types) for a good overview of how different data types are represented in memory.

### Function explanation

-   `htobe64` (Host to Big-Endian):\
    This function converts a 64-bit integer from the host's native byte order to a big-endian representation. If the host is already big-endian, the function does nothing. If the host is little-endian, it reverses the order of the bytes.
-   `htole64` (Host to Little-Endian):\
    This function converts a 64-bit integer from the host's native byte order to a little-endian representation. If the host is already little-endian (like most modern computers), the function does nothing. If the host is big-endian, it reverses the byte order.
-   `be64toh` (Big-Endian to Host):\
    This function performs the reverse operation of htobe64. It converts a 64-bit integer from a big-endian representation to the host's native byte order. This is useful when reading data from a network stream or file that is known to be in big-endian format.
-   `le64toh` (Little-Endian to Host):\
    This function performs the reverse of htole64. It converts a 64-bit integer from a little-endian representation to the host's native byte order. This is commonly used when reading data from files created on a little-endian machine.
