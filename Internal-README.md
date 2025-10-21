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

### Cloning the repository (on the `server` VM)

Create an SSH key on your (`server`) VM.

```bash
ssh-keygen
```

Now just accept the default destination and choose no passkey for ease of use (otherwise you have to enter a passkey every time you do `git pull`). Afterwards, print the public key:

```bash
cat ~/.ssh/id_rsa.pub
```

Add the key to your GitLab account and then clone the repository:

```bash
git clone <repository-ssh-url> -- in this case...
git clone git@gitlab.gbar.dtu.dk:bruteforcebrigade/os-challenge-bruteforcebrigade.git
```

### Navigate to the right folders

On the **server** VM:

```bash
cd os-challenge-bruteforcebrigade
```

On the **client** VM:

```bash
cd os-challenge-common
```

### Switching to a certain branch

```bash
git fetch --all
git checkout <branch-name>
```

### Before you start coding

I recommend:

-   watching the 2 video lectures on C programming
-   watching the video lecture on TCP/IP to get a good understanding of the internet protocols

### Making a basic TCP server

Follow [this guide](https://www.tutorialspoint.com/unix_sockets/index.htm) to create a basic TCP server. Read first about sockets and TCP connections in the [Knowledge Base](#knowledge-base) below. Afterwards, implement a simple TCP server in your own `c`-file.

Handy pages:

-   [Socket structures](https://www.tutorialspoint.com/unix_sockets/socket_structures.htm)

I've already put some code in `server.c` that accepts a connection, reads the data sent by the `client` VM and sends a (placeholder `69`) response back.

#### How to create a TCP server (conceptually)

Try this out!

-   Create a socket with the `socket()` system call.
-   Bind the socket to an address using the `bind()` system call.
-   Listen for connections with the `listen()` system call.
-   Accept a connection with the `accept()` system call.
-   Send and receive data using the `read()` and `write()` system calls.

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

How to get the hostname?

```bash
vagrant@server:~$ hostname -I
```

For example:

```bash
vagrant@client:~/os-challenge-common/arm64/bin/linux$ ./client localhost 80 100 3 1 3 50 100 0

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

### Sockets

---

#### File Descriptors

In Unix, every I/O action is done by writing or reading a **file descriptor**. A file descriptor is just an **integer** associated with an open file and it can be a network connection, a text file, a terminal, or something else.

To a programmer, a socket looks and behaves much like a low-level file descriptor. This is because commands such as read() and write() work with sockets in the same way they do with files and pipes.

---

#### What is a socket?

A socket is defined by a combination of three key components:

-   **IP Address**: This is the unique identifier for a device on a network (e.g., 192.168.1.1). It specifies the machine where the application is running.
-   **Port Number**: A logical address that identifies a specific application or service on that machine (e.g., port 80 for HTTP, port 25 for SMTP). It allows multiple applications to use the same IP address without conflict.
-   **Protocol Type**: This specifies the communication protocol being used, most commonly TCP (Transmission Control Protocol) or UDP (User Datagram Protocol).

For example, a socket might be identified as `192.168.1.1:80/TCP`. This signifies a TCP connection to the web server on the device with the IP address `192.168.1.1` through port 80.

---

#### How a socket works

Imagine two people trying to talk on the phone.

-   The IP address is like the phone number
-   The port number is like the extension (+32, +01, ...)
-   The socket is the _whole_ phone itself: the device you use to make the call.

When two programs want to communicate over a network, they **each** create a socket:

-   A server program creates a socket, binds it to a specific IP address and port, and then "_listens_" for incoming connections.
-   A client program creates its _own_ socket and "_connects_" to the server's socket **using the server's IP address and port number**.
-   Once a connection is established, data can be transmitted in **both directions** between the two sockets.

---

#### Socket types

The two first types are the most commonly used.

-   **Stream Sockets**
    -   Delivery in a networked environment is guaranteed. They're **connection-oriented** because you need to establish a connection before you can send or receive data.
    -   If you send through the stream socket three items "A, B, C", they will arrive in the same order − "A, B, C".
    -   These sockets use **TCP** (Transmission Control Protocol) for data transmission.
    -   If delivery is impossible, the sender receives an error indicator.
-   **Datagram Sockets**

    -   Delivery in a networked environment is **not** guaranteed.
    -   They're **connectionless** because you don't need to have an open connection as in Stream Sockets − you build a packet with the destination information and send it out.
    -   They use **UDP** (User Datagram Protocol).

-   **Raw Sockets**
-   **Sequenced Packet Sockets**

---

### IP Addresses

The IP host address, or more commonly just IP address, is used to identify hosts connected to the Internet. IP stands for **Internet Protocol** and refers to the Internet Layer of the overall network architecture of the Internet.

An IP address is a **32-bit quantity interpreted as four 8-bit numbers or octets**. Each IP address **uniquely** identifies

-   the participating user network
-   the host on the network
-   the class of the user network

An IP address is usually written in a dotted-decimal notation of the form N1.N2.N3.N4, where each Ni is a decimal number between 0 and 255 decimal (00 through FF hexadecimal).

---

#### Address classes

IP addresses are managed and created by the Internet Assigned Numbers Authority (IANA). There are five different address classes. You can determine which class an IP address is in by examining the first four bits of the IP address.

| Class | Leftmost bits | Start address | Finish address  |
| ----- | ------------- | ------------- | --------------- |
| A     | 0xxx          | 0.0.0.0       | 127.255.255.255 |
| B     | 10xx          | 128.0.0.0     | 191.255.255.255 |
| C     | 110x          | 192.0.0.0     | 223.255.255.255 |
| D     | 1110          | 224.0.0.0     | 239.255.255.255 |
| E     | 1111          | 240.0.0.0     | 255.255.255.255 |

---

#### Subnet Masks

A subnet mask is a 32-bit number that masks an IP address and **divides the IP address into two parts**:

-   network address (the first part of the address that identifies the network)
-   host address (address of a specific machine on the subnet)

A subnet mask consists of a series of ones followed by a series of zeros.

---

#### Host Names

A host name is a **textual label** that corresponds to the **numerical IP address** of a host. Host names are easier to remember than IP addresses.\
The correspondence between host names and IP addresses is maintained in a file called `hosts`. On most of the systems, this file is found in the `/etc` directory.

Entries in this file look like the following:

```plaintext
127.0.0.1           localhost
192.217.44.207      nalanda metro
153.110.31.18       netserve
153.110.31.19       mainserver centeral
153.110.31.20       samsonite
64.202.167.10       ns3.secureserver.net
64.202.167.97       ns4.secureserver.net
66.249.89.104       www.google.com
68.178.157.132      services.amrood.com
```

---

#### Server vs Client

-   A **server** is a program that waits for requests from other programs (the clients) and responds to them.
-   A **client** is a program that sends requests to another program (the server).

---

#### Types of server

-   **Iterative Server**
    -   This is the simplest form of server
    -   A server process serves one client and after completing the first request, it takes request from another client. Meanwhile, another client keeps waiting.
-   **Concurrent Server**
    -   This type of server runs multiple concurrent processes to serve many requests at a time
    -   Because one process may take longer and another client cannot wait for so long.
    -   The simplest way to write a concurrent server under Unix is to fork a child process to handle each client separately.

---

#### Server-client workflow

![Socket Client-Server Workflow](images/socket_client_server.gif)

---

### Endianness

Denote:

-   MSB = _Most Significant <u>Byte</u>_ (the "big end")
-   LSB = _Least Significant <u>Byte</u>_ (the "little end").

We use the following 4-byte (32-bit) hexadecimal number as an example: `0x87654321`:

| MSB  |      |      | LSB  |
| ---- | ---- | ---- | ---- |
| 0x87 | 0x65 | 0x43 | 0x21 |

Depending on which byte (the MSB or the LSB) is stored at the **<u>lowest</u>** memory address, we distinguish between Big Endian and Little Endian systems.

---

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

---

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

---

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
