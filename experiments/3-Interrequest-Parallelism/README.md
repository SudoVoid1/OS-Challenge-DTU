# Experiment 3: _Inter-Request Parallelism_

_Conducted by Vincent Van Schependom_

---

## 1. Overview

Multiprocessing and multithreading are two common ways to achieve parallelism in concurrent server applications. In this experiment, we will implement a parallel version of our `server` using both of these techniques. We will compare their performance, resource usage, and complexity.

### 1.1 Types of Parallelism

There are two types of parallelism we will consider:

1. **Inter-Request Parallelism**:
    - Handling multiple client connections simultaneously.
    - This is crucial so that one client's long-running bruteforce request does not block others.
2. **Intra-Request Parallelism**:
    - Distributing the bruteforcing workload of a single client request across multiple processes or threads.
    - For a single client request with a huge range (e.g., 0 to 1,000,000,000), we can use multiple CPU cores to check parts of that range simultaneously, finding the answer faster.

#### Which to choose?

If we could only choose one of the above, in theory, each type works best if:

|                        | **Inter-Request Parallelism**            | **Intra-Request Parallelism**    |
| ---------------------- | ---------------------------------------- | -------------------------------- |
| **Number of requests** | Many requests                            | Few requests                     |
| **Request difficulty** | Low to moderate difficulty (small range) | Very high difficulty (big range) |

#### Combining Both

We can combine both types of parallelism in a single server implementation, but should be careful to **avoid overwhelming the scheduler with too many processes/threads**.

### 1.2 Scope of this Experiment

In this experiment, we will only focus on **inter-request parallelism**. This means that we will try to handle (many) client requests using a **separate process or thread for each of the requests**.

In a later experiment, we will implement **intra-request parallelism** by distributing the bruteforce workload of a single request across multiple processes/threads to handle very high difficulty requests.

### 1.3 Comparison of Server Implementations

We will compare three primary server implementations for **inter-request parallelism**:

1. **Synchronous Server**
    - This is the original baseline (milestone) server from `experiments/1-baseline`.
    - Handles one client at a time, blocking other clients until the current request is completed.
2. **Multiprocess Server**
    - Uses the `fork()` system call to create a **new process for each client connection**
    - Each process runs independently, with its **own memory space**.
        - No need for synchronization mechanisms (locks) since there is no shared data.
        - High overhead (in terms of memory and CPU) due to process creation and destruction.
3. **Multithreaded Server**
    - Uses `pthread_create()` to create a **new thread for each client connection**
    - Threads share the **same memory space**
        - Requires synchronization mechanisms (locks, mutexes) to protect shared data.
        - More lightweight than processes, but still has overhead due to context switching and synchronization.

## 2. Implementation

### 2.1 Multiprocess Server (`fork`-per-request)

This is implemented in `server_mp.c`.

-   **How it works:** The main server loop `accept()`s a connection and immediately calls `fork()`.

    -   The Parent Process closes the client socket and loops back to `accept()` instantly, ready for the next client.
    -   The Child Process inherits the client socket, calls `handle_client()`, sends the response, and then `exit()`.

-   **Pros:**

    -   **Simplicity**: Very easy to implement from the synchronous model.
    -   **Isolation**: Each client is handled in its own process. A crash in one child process will not affect the server or other clients.
    -   **No Shared State**: No need for mutexes or locks, as memory is **not** shared

-   **Cons:**

    -   **High Overhead:** `fork()` is a "heavy" system call. Creating and destroying a full process for every single connection is slow and resource-intensive.
    -   **Poor Scalability:** Cannot handle thousands of concurrent connections. The OS will be overwhelmed by process management.

### 2.2 Multithreaded Server (`pthread`-per-request)

This is implemented in `server_pool.c`, `threadpool.h` and `threadpool.c`.

-   **How it works:** The main server loop `accept()`s a connection and immediately calls `pthread_create()` to spawn a new thread.

    1. On startup, the server creates
        - a **fixed number of worker threads** (equal to the number of **CPU cores**, which is 4 in the case of the `server` VM)
        - a thread-safe task queue (implemented using a mutex and condition variables).
    2. The main thread's only job is to `accept()` connections.
    3. When a client connects, the main thread bundles the `client_fd` into a "task" and adds it to the queue (a very fast, non-blocking operation).
    4. The worker threads wait for tasks to appear in the queue. One of them will grab the task, call `handle_client()`, and then go back to waiting for more tasks.

-   **Pros:**

    -   **High Performance**: Extremely fast. Thread creation overhead is paid only once at the start.
    -   **Low Latency**: The main thread is never blocked and can accept new clients instantly.
    -   **Resource Efficient**: Manages resources perfectly. The server will only ever run $N=4$ concurrent brute-force jobs, preventing it from being overwhelmed.

-   **Cons:**

    -   **Complexity**: Requires implementing a **thread-safe queue** with **mutexes** and **condition variables** (i.e. `pthread_mutex_t` and `pthread_cond_t`).
    -   **Shared State**: All threads share the **same memory**. Global variables (like the log file `g_logf`) must be protected by mutexes to prevent race conditions.

## 3. Difficulties during implementation

### 3.1 Multithreaded Logging

In a first implementation of this experiment, the `timelog.h` script was modified to be thread-safe using a mutex. This implementation correctly logged timestamps from multiple threads, but was very slow, because each thread had to acquire the mutex on `server_pool.log` before logging anything. This caused a bottleneck, as threads spent a lot of time waiting to log their timestamps, as could be seen from the diagnostic output of `performance/compare.py`.

To solve this, the logging mechanism was changed to use **per-thread log buffers**. Each thread maintains its own in-memory log buffer (a string), and appends timestamps to it without any locking. Only when the server is shut down (using `Ctrl+C`), all threads get joined, and each thread flushes its log buffer to the shared log file `server_pool.log`.

### 3.2 `SHA256` with Multiple Threads

OpenSSL's SHA256 implementation uses internal locking mechanisms to ensure thread safety. When multiple threads all use SHA256 simultaneously, they end up competing for these locks, which caused severe performance degradation in my first implementations of `server_pool.c`.

This was only a problem in the multithreaded server `server_pool`, as the multiprocess server `server_mp` spawns separate processes with their **own memory space** (and thus separate OpenSSL state copies) and the sequential server `server` only has one thread, of course.

To solve this, I stopped using the `SHA256()` _all-in-one_ function. Instead, I created a separate `SHA256_CTX` context for each thread and called all three functions myself on this context: each thread initializes its own context using `SHA256_Init()`, updates it with `SHA256_Update()`, and finalizes it with `SHA256_Final()`. This eliminated contention on OpenSSL's internal locks, and restored performance.

## 4. Testing and Evaluation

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

## 5. Results

TODO: Test on the VM and collect results!

## 6. Conclusion

In this experiment, we successfully implemented inter-request parallelism using both multiprocessing and multithreading techniques. The multiprocess server provided simplicity and isolation but suffered from high overhead and poor scalability. In contrast, the multithreaded server offered high performance and resource efficiency, albeit at the cost of increased complexity due to shared state management.

TODO: Summarize findings from the results and discuss trade-offs between the two approaches.
