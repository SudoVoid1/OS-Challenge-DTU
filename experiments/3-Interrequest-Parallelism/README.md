# Experiment 3: _Inter-Request Parallelism_

_Conducted by Vincent Van Schependom_

---

## 1. Overview

Multiprocessing and multithreading are two common ways to achieve parallelism in concurrent server applications, like our `server` that receives multiple client hash-requests. In this experiment, we will implement a parallel version of our `server` using both of these techniques. We will compare their performance, resource usage, and complexity.

### 1.1 Types of Parallelism

There are two types of parallelism we will consider in this OS challenge:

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
        - _In theory_ high overhead (in terms of memory and CPU) due to process creation and destruction.
3. **Multithreaded Server**
    - Uses `pthread_create()` to create a **new thread for each client connection**
    - Threads share the **same memory space**
        - Requires synchronization mechanisms (locks, mutexes) to protect shared data.
        - _In theory_ more lightweight than processes, but still has overhead due to context switching and synchronization.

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
        - a **thread pool** with a **fixed number of worker threads** (equal to the number of **CPU cores**, which is 4 in the case of the `server` VM)
        - a thread-safe task queue (implemented using a mutex and condition variables).
    2. The main thread's only job is to `accept()` connections.
    3. When a client connects, the main thread bundles the `client_fd` into a "task" and adds it to the queue (a very fast, non-blocking operation).
    4. The worker threads wait for tasks to appear in the queue. One of them will grab the task, call `handle_client()`, and then go back to waiting for more tasks.

-   **Pros:**

    -   **High Performance**: Extremely fast. Thread creation overhead is paid only once at the start.
    -   **Low Latency**: The main thread is never blocked and can accept new clients instantly.
    -   **Resource Efficient**: Manages resources perfectly. The server will only ever run $N=4$ concurrent brute-force jobs, preventing it from being overwhelmed.

-   **Cons:**

    -   **Complexity**: Requires implementing a **thread-safe queue** with **mutexes** and **condition variables** (i.e. `pthread_mutex_t` and `pthread_cond_t`). The condition variables are used to signal worker threads when new tasks are available.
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

I ran a couple of different `client` scripts, which can all be found in `benchmark-clients/`. These scripts send multiple requests to the server with varying difficulties and delays.

> _Note_:
> priorities and repetition probabilities are _not_ relevant for this experiment and are thus not mentioned in the results.

### Test 1: Many small, easy requests

#### I) Specifications

|                            |                       |
| -------------------------- | --------------------- |
| **Client script**          | `run-client-rapid.sh` |
| **Number of requests**     | 50                    |
| **Difficulty**             | 300,000               |
| **Delay between requests** | 6,000 $\mu s$ = 6ms   |
| **Seed**                   | 3435245               |

#### II) Results

| Metric                 | Synchronous Server | Multiprocess Server | Multithreaded Server |
| ---------------------- | ------------------ | ------------------- | -------------------- |
| **Total time (s)**     | 0.36               | 0.36                | 0.36                 |
| **Throughput (req/s)** | 138.88             | 139.16              | 140.82               |
| **Mean latency (ms)**  | 6.71               | 8.61                | 9.22                 |
| **Std. latency (ms)**  | 2.99               | 5.35                | 7.32                 |
| **Min latency (ms)**   | 0.35               | 0.35                | 0.35                 |
| **Max latency (ms)**   | 15.37              | 27.42               | 31.95                |

![test 1 - total time](performance/runs-on-vm/client-rapid/graphs/6_total_execution_time.png)
![test 1 - concurrency](performance/runs-on-vm/client-rapid/graphs/4_concurrency_timeline.png)
![test 1 - boxplot request duration](performance/runs-on-vm/client-rapid/graphs/1_duration_distribution_boxplot.png)

#### III) Analysis

In this test with many small, easy requests, both the multiprocess and multithreaded servers performed similarly to the synchronous server in terms of total time and throughput. This is because [todo]. In terms of overhead [todo]. In the table, we see that [todo].

### Test 2: Many small, harder requests

Now, we use the same parameters as in Test 1, but increase the difficulty of each request by a factor of 10, to 3,000,000.

#### I) Specifications

|                            |                              | comparison to previous test |
| -------------------------- | ---------------------------- | --------------------------- |
| **Client script**          | `run-client-rapid-harder.sh` |                             |
| **Number of requests**     | 50                           | _unchanged_                 |
| **Difficulty**             | **3,000,000**                | **increased** by factor 10  |
| **Delay between requests** | 6,000 $\mu s$ = 6ms          | _unchanged_                 |
| **Seed**                   | 3435245                      | _unchanged_                 |

#### II) Results

| Metric                 | Synchronous Server | Multiprocess Server | Multithreaded Server |
| ---------------------- | ------------------ | ------------------- | -------------------- |
| **Total time (s)**     | 2.59               | 1.36                | 1.35                 |
| **Throughput (req/s)** | 19.30              | 36.83               | 37.02                |
| **Mean latency (ms)**  | 51.75              | 718.43              | 103.55               |
| **Std. latency (ms)**  | 31.96              | 399.13              | 64.17                |
| **Min latency (ms)**   | 0.38               | 0.34                | 0.34                 |
| **Max latency (ms)**   | 112.91             | 1244.30             | 235.05               |

![test 1 - total time](performance/runs-on-vm/client-rapid-harder/graphs/6_total_execution_time.png)
![test 1 - concurrency](performance/runs-on-vm/client-rapid-harder/graphs/4_concurrency_timeline.png)
![test 1 - boxplot request duration](performance/runs-on-vm/client-rapid-harder/graphs/1_duration_distribution_boxplot.png)

#### III) Analysis

When we compare the results to the first experiment (where requests were 10 times easier), we see that [todo analyse and compare both tables. Explain the differences between all methods.]

### Test 3: Milestone test

[todo: introduction]

#### I) Specifications

|                            |                                |
| -------------------------- | ------------------------------ |
| **Client script**          | `run-client-milestone.sh`      |
| **Number of requests**     | 100                            |
| **Difficulty**             | 30,000,000                     |
| **Delay between requests** | 600,000 $\mu s$ = 600ms = 0.6s |
| **Seed**                   | 3435245                        |

#### II) Results

| Metric                 | Synchronous Server | Multiprocess Server | Multithreaded Server |
| ---------------------- | ------------------ | ------------------- | -------------------- |
| **Total time (s)**     | 61.52              | 60.30               | 60.30                |
| **Throughput (req/s)** | 1.63               | 1.66                | 1.66                 |
| **Mean latency (ms)**  | 615.04             | 635.10              | 637.44               |
| **Std. latency (ms)**  | 346.85             | 346.44              | 347.76               |
| **Min latency (ms)**   | 3.43               | 3.33                | 3.32                 |
| **Max latency (ms)**   | 1213.38            | 1126.68             | 1151.60              |

![test 1 - total time](performance/runs-on-vm/client-milestone/graphs/6_total_execution_time.png)
![test 1 - concurrency](performance/runs-on-vm/client-milestone/graphs/4_concurrency_timeline.png)
![test 1 - boxplot request duration](performance/runs-on-vm/client-milestone/graphs/1_duration_distribution_boxplot.png)

#### III) Analysis

[todo analyse results]. On the second figure above, we can see that due to the non-ideal ratio between difficulty and delay, there are a lot of 'stairs' in the concurrency graph, indicating that the server is often idle waiting for new requests. This limits the potential speedup we can achieve with inter-request parallelism and highlights the need to split up high-difficulty requests using intra-request parallelism (see other experiments).

### Test 4: Shorter-delay Milestone

[todo: introduction] In the previous test, the delay between requests was quite high (600ms), which limited the potential speedup we could achieve with inter-request parallelism. In this test, we reduce the delay between requests to 60ms, to better saturate the server.

#### I) Specifications

|                            |                                    | comparison to previous test |
| -------------------------- | ---------------------------------- | --------------------------- |
| **Client script**          | `run-client-milestone-faster.sh`   |                             |
| **Number of requests**     | 100                                | _unchanged_                 |
| **Difficulty**             | 30,000,000                         | _unchanged_                 |
| **Delay between requests** | **200,000 $\mu s$ = 200ms = 0.2s** | **decreased** by factor 3   |
| **Seed**                   | 3435245                            | _unchanged_                 |

#### II) Results

| Metric                 | Synchronous Server | Multiprocess Server | Multithreaded Server |
| ---------------------- | ------------------ | ------------------- | -------------------- |
| **Total time (s)**     | 61.93              | 32.04               | 31.97                |
| **Throughput (req/s)** | 1.61               | 3.12                | 3.13                 |
| **Mean latency (ms)**  | 619.12             | **11175.19**        | 1256.86              |
| **Std. latency (ms)**  | 346.85             | 6391.06             | 704.17               |
| **Min latency (ms)**   | 3.47               | 3.45                | 11.40                |
| **Max latency (ms)**   | 1146.20            | **23439.40**        | 2261.13              |

![test 1 - total time](performance/runs-on-vm/client-milestone-faster/graphs/6_total_execution_time.png)
![test 1 - concurrency](performance/runs-on-vm/client-milestone-faster/graphs/4_concurrency_timeline.png)
![test 1 - boxplot request duration](performance/runs-on-vm/client-milestone-faster/graphs/1_duration_distribution_boxplot.png)

#### III) Analysis

[todo analyse results].

### Test 5: One, single, big request

[todo: introduction]

#### I) Specifications

|                            |                            |
| -------------------------- | -------------------------- |
| **Client script**          | `run-client-single-big.sh` |
| **Number of requests**     | 1                          |
| **Difficulty**             | 100,000,000                |
| **Delay between requests** | Doesn't matter             |
| **Seed**                   | 3435240                    |

#### II) Results

| Metric                      | Synchronous Server | Multiprocess Server | Multithreaded Server |
| --------------------------- | ------------------ | ------------------- | -------------------- |
| **Total time (s)**          | 3.77               | 3.85                | 3.77                 |
| **Latency=total time (ms)** | 3765.03            | 3852.51             | 3772.05              |

![test 5 - request duration](performance/runs-on-vm/client-single-big/graphs/2_duration_histograms_overlay.png)

#### III) Analysis

[todo analyse results]. On the figure above, we see the $\log_{10}$ of the request duration in milliseconds. We observe that the baseline server has the lowest duration, closely followed by the multithreaded server. The multiprocess server has the highest duration, due to the overhead of process creation and destruction. [todo elaborate].

### Test 5: One, single, small request

[todo: introduction]

#### I) Specifications

|                            |                              | Comparison to previous test  |
| -------------------------- | ---------------------------- | ---------------------------- |
| **Client script**          | `run-client-single-small.sh` |                              |
| **Number of requests**     | 1                            | _unchanged_                  |
| **Difficulty**             | 100,000                      | **decreased** by factor 1000 |
| **Delay between requests** | Doesn't matter               | _unchanged_                  |
| **Seed**                   | 3435240                      | _unchanged_                  |

#### II) Results

| Metric                      | Synchronous Server | Multiprocess Server | Multithreaded Server |
| --------------------------- | ------------------ | ------------------- | -------------------- |
| **Latency=total time (ms)** | 5.10               | 9.23                | 5.05                 |

![test 5 - request duration](performance/runs-on-vm/client-single-small/graphs/2_duration_histograms_overlay.png)

#### III) Analysis

[todo analyse results]. On the figure above, we see the $\log_{10}$ of the request duration in milliseconds. We observe that the baseline server has the lowest duration, extremely closely followed by the multithreaded server. The multiprocess server has the highest duration, due to the overhead of process creation and destruction.

Why is the multithreaded server slightly faster than the baseline here? Even though all three `server` implementations were ran on the same VM under similar conditions, small variations in CPU load and scheduling can lead to minor differences in execution time, which is especially noticeable for very short tasks. This noise caused the multithreaded server to appear slightly faster than the baseline in this specific test case.

## 6. Conclusion

In this experiment, we successfully implemented inter-request parallelism using both multiprocessing and multithreading techniques. The multiprocess server provided simplicity and isolation but suffered from high overhead and poor scalability. In contrast, the multithreaded server offered high performance and resource efficiency, albeit at the cost of increased complexity due to shared state management.

[TODO: Summarize findings from the results and discuss trade-offs.]
