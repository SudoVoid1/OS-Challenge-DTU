# Experiment 3: _Inter-Request Parallelism_

Multiprocessing and multithreading are two common ways to achieve parallelism in concurrent server applications.

## 1. Overview

In this experiment, we will implement a parallel version of our `server` using both multiprocessing and multithreading techniques. We will compare their performance, resource usage, and complexity.

### 1.1 Types of Parallelism

1. **Inter-Request Parallelism**:
    - Handling multiple client connections simultaneously.
    - This is crucial so that one client's long-running bruteforce request does not block others.
2. **Intra-Request Parallelism**:
    - Distributing the bruteforcing workload of a single client request across multiple processes or threads.
    - For a single client request with a huge range (e.g., 0 to 1,000,000,000), we can use multiple CPU cores to check parts of that range simultaneously, finding the answer faster.

### 1.2 Comparison

We will compare three primary server implementations for **inter-request parallelism**:

1. **Synchronous Server**
    - This is the original baseline (milestone) server from `experiments/1-baseline`.
    - Handles one client at a time, blocking other clients until the current request is completed.
2. **Multiprocess Server**
    - Uses the `fork()` system call to create a **new process for each client connection**
    - Each process runs independently, with its **own memory space**.
3. **Multithreaded Server**
    - Uses `pthread_create()` to create a **new thread for each client connection**
    - Threads share the **same memory space**, which can lead to lower overhead but requires careful synchronization

## 2. Implementation

### 2.1 Multiprocess Server (`fork`-per-client)

In `server_mp.c`.

-   **How it works:** The main server loop `accept()`s a connection and immediately calls `fork()`.

    -   The Parent Process closes the client socket and loops back to `accept()` instantly, ready for the next client.
    -   The Child Process inherits the client socket, calls `handle_client()`, sends the response, and then `exit()`.

-   **Pros:**

    -   **Simplicity**: Very easy to implement from the synchronous model.
    -   **Isolation**: Each client is handled in its own process. A crash in one child process will not affect the server or other clients.
    -   **No Shared State**: No need for mutexes or locks, as memory is **not** shared (e.g., `g_logf` is just a copied file descriptor, which is fine).

-   **Cons:**

    -   **High Overhead:** `fork()` is a "heavy" system call. Creating and destroying a full process for every single connection is slow and resource-intensive.
    -   **Poor Scalability:** Cannot handle thousands of concurrent connections (the "C10k problem"). The OS will be overwhelmed by process management.

### 2.2 Multithreaded Server (`pthread`-per-client)

Implemented in `server_pool.c`, `threadpool.h` and `threadpool.c`.

-   **How it works:** The main server loop `accept()`s a connection and immediately calls `pthread_create()` to spawn a new thread.

    1. On startup, the server creates a fixed number of worker threads (e.g., equal to the number of CPU cores) and a thread-safe task queue.
    2. The main thread's only job is to accept() connections.
    3. When a client connects, the main thread bundles the client_fd into a "task" and adds it to the queue (a very fast, non-blocking operation).
    4. The worker threads wait for tasks to appear in the queue. One of them will grab the task, call handle_client(), and then go back to waiting for more tasks.

-   **Pros:**

    -   High Performance: Extremely fast. Thread creation overhead is paid only once at the start.
    -   Low Latency: The main thread is never blocked and can accept new clients instantly.
    -   Resource Efficient: Manages resources perfectly. The server will only ever run N concurrent brute-force jobs, preventing it from being overwhelmed.

-   **Cons:**

    -   Complexity: Requires implementing a thread-safe queue with mutexes and condition variables.
    -   Shared State: All threads share the same memory. Global variables (like g_logf) must be protected by mutexes to prevent race conditions. (See timelog.h).

### Concurrency-aware Logging

The `timelog.h` script was modified to be thread-safe using a mutex. It also correctly logs the Process ID (`PID`) for the multiprocessing version or the Thread ID (`TID`) for the multithreading versions.

## 3. Testing and Evaluation

The three servers `server`, `server_mp`, and `server_pool` can be built using the provided `Makefile`. They each write to separate log files: `server_baseline.log`, `server_mp.log`, and `server_pool.log`.

If you copy these log files to the `performance/logs` directory, the `compare.py` script in `performance/` can generate comparison graphs for request latency, throughput, and CPU usage.

In order to use the `compare.py` script, ensure you have the necessary Python packages installed (inside a conda environment):

```bash
pip install pandas seaborn matplotlib tabulate
```

Then run the script:

```bash
python3 performance/compare.py
```
