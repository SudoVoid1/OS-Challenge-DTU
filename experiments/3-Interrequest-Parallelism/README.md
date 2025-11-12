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

### 2.2 Multithreaded Server (threadpool)

This is implemented in `server_pool.c`, `threadpool.h` and `threadpool.c`.

-   **How it works:**: A **thread pool** design is used to limit the number of concurrent threads to a fixed number (equal to the number of CPU cores, which is 4 in the case of the `server` VM).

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

In this test with many small, easy requests, all three servers perform similarly in terms of total time and throughput. This is because the requests are so lightweight (300,000 difficulty with only ~7ms mean latency) that they **complete faster than new requests arrive** (6ms delay). Consequently, there is minimal opportunity for parallelism to provide an advantage. The synchronous server can handle each request and return to accepting the next connection before another client connects.

In terms of overhead, we observe a clear increase in both mean and maximum latency for the parallel implementations. The synchronous server has the lowest mean latency (6.71ms), while the multiprocess server (8.61ms) and multithreaded server (9.22ms) show 28% and 37% increases respectively. This overhead stems from the cost of creating processes/threads and managing the task queue, which becomes noticeable when the actual work is very quick.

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

![test 2 - total time](performance/runs-on-vm/client-rapid-harder/graphs/6_total_execution_time.png)
![test 2 - concurrency](performance/runs-on-vm/client-rapid-harder/graphs/4_concurrency_timeline.png)
![test 2 - boxplot request duration](performance/runs-on-vm/client-rapid-harder/graphs/1_duration_distribution_boxplot.png)

#### III) Analysis

When we compare the results to the first experiment (where requests were 10 times easier), we see a dramatic shift in the performances of the servers. The parallel implementations now provide substantial benefits: both the multiprocess and multithreaded servers complete all requests in approximately 1.35 seconds, achieving a 1.9x speedup over the synchronous server (2.59 seconds). This translates to nearly doubling the throughput, from 19.30 req/s to ~37 req/s.

The reason for this improvement is that with the 10x increase in difficulty, each request now takes approximately 50ms to complete (as seen in the synchronous server's mean latency). Since requests arrive every 6ms but take 50ms to process, multiple requests quickly queue up. The parallel servers can process up to 4 requests simultaneously (limited by the 4 CPU cores), while the synchronous server must handle them sequentially.

However, this parallelism comes at a cost in terms of individual request latency. The multiprocess server shows extremely high mean latency (718ms) and maximum latency (1244ms), far exceeding both the synchronous server and the multithreaded server. This occurs because the multiprocess server spawns a new process for every incoming request without limiting concurrency. With requests arriving rapidly (every 6ms) and taking ~50ms each to complete, dozens of processes accumulate, all competing for CPU time. This process explosion causes severe context-switching overhead and scheduler contention.

The reason the **total time is the same for both parallel servers** is that they are both CPU-bound. The total time to complete the entire batch of 50 requests is determined by the total computational work divided by the 4 available CPU cores. **Both servers successfully saturate all 4 cores**.

-   The multithreaded server does this **efficiently**: it runs exactly 4 jobs at a time, so context-switching is low. Other jobs wait in the queue, which increases their latency.
-   The multiprocess server does this **inefficiently**: it runs dozens of processes at once, each making tiny bits of progress. The massive context-switching and scheduler contention dramatically increases the latency for each individual request, but the 4 CPUs are still fully utilized, leading to the same overall throughput and total time.

The multithreaded server performs much better, with mean latency (103.55ms) only about 2x higher than the synchronous server. The thread pool design with 4 worker threads prevents the server from being overwhelmed: it processes exactly 4 requests concurrently while queuing others.

### Test 3: Milestone test

This test simulates a more realistic server workload with moderate difficulty requests (30,000,000) arriving at regular intervals (600ms). The relatively long delay between requests means the server has ample time to complete each request before the next one arrives, limiting the potential for inter-request parallelism, as we will see.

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

![test 3 - total time](performance/runs-on-vm/client-milestone/graphs/6_total_execution_time.png)
![test 3 - concurrency](performance/runs-on-vm/client-milestone/graphs/4_concurrency_timeline.png)
![test 3 - boxplot request duration](performance/runs-on-vm/client-milestone/graphs/1_duration_distribution_boxplot.png)

#### III) Analysis

The results show that all three server implementations perform **nearly identically**, with total execution times around 60-61 seconds and minimal differences in latency metrics. The parallel implementations provide essentially no benefit in this scenario, achieving only a marginal improvement in total time (~1.2 seconds, or 2%).

This outcome is expected given the test parameters. With a 600ms delay between requests and mean request latencies around 615-637ms, each request typically completes just before or shortly after the next one arrives, causing **requests to be processed nearly sequentially** regardless of the server architecture. The concurrency timeline graph confirms this: the "staircase" pattern shows that the server frequently sits idle waiting for the next client connection, rather than processing multiple requests simultaneously.

##### IV) Conclusion

This test **highlights the fundamental limitation of inter-request parallelism**: it can only provide speedup **when multiple requests overlap in time**. On the second figure above, we can see that due to the non-ideal ratio between difficulty and delay, there are a lot of 'stairs' in the concurrency graph, indicating that the server is often idle waiting for new requests. This highlights the need to split up high-difficulty requests using intra-request parallelism (see other experiments).

### Test 4: Shorter-delay Milestone

In the previous test, the delay between requests was quite high (600ms), which limited the potential speedup we could achieve with inter-request parallelism. In this test, we reduce the delay between requests to 200ms (a 3x decrease) while keeping the same difficulty level, **creating significant overlap** between requests and allowing us to evaluate how well each server architecture handles higher concurrent load.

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

![test 4 - total time](performance/runs-on-vm/client-milestone-faster/graphs/6_total_execution_time.png)
![test 4 - concurrency](performance/runs-on-vm/client-milestone-faster/graphs/4_concurrency_timeline.png)
![test 4 - boxplot request duration](performance/runs-on-vm/client-milestone-faster/graphs/1_duration_distribution_boxplot.png)

#### III) Analysis

By reducing the inter-request delay from 600ms to 200ms while keeping the same difficulty (and thus ~600ms processing time per request), we create a scenario where requests arrive much faster than they can be completed.

The **synchronous** server shows essentially **identical** performance to Test 3 (61.93s vs 61.52s total time), as it processes requests sequentially regardless of how quickly they arrive. Its mean latency (619.12ms) and standard deviation (346.85ms) remain unchanged, confirming that the bottleneck is purely computational: it simply queues incoming requests and processes them one by one.

The parallel implementations achieve approximately 1.94x speedup, completing all requests in ~32 seconds compared to ~62 seconds for the synchronous server. This **near-doubling of throughput** (from 1.61 to ~3.12 req/s) demonstrates effective use of the 4 available CPU cores to process multiple requests concurrently.

However, the **multiprocess server exhibits catastrophic latency degradation**. Its mean latency of 11,175ms (over 11 seconds) and maximum latency of 23,439ms (over 23 seconds) represent a 18x and 20x increase respectively compared to the synchronous server. This occurs because the multiprocess server spawns a new process for every incoming connection without any concurrency control. This enormous number of processes overwhelm the scheduler, causing severe CPU contention.

This is the same "throughput vs. latency" effect from Test 2, but magnified. "Total time" measures the throughput of the entire system (how long to process the 100-request batch), while "latency" measures the response time for individual clients. Both parallel servers are CPU-bound and fully saturate all 4 CPU cores. Therefore, they process the total batch of 100 requests in the same amount of time (≈32s), achieving the same high throughput.

The multithreaded server with thread pool performs far better, with mean latency of 1,256ms and maximum of 2,261ms. This is roughly 9x lower than the multiprocess server. While this is still approximately 2x higher than the synchronous server's latency, it represents a reasonable trade-off: the thread pool limits concurrency to 4 active requests at a time, allowing efficient parallel processing without overwhelming system resources. Requests queue in memory (which is fast) rather than all competing for CPU simultaneously.

The concurrency timeline clearly shows that both parallel servers maintain high utilization throughout the test period, unlike the sequential pattern in Test 3. The multithreaded server shows consistent, controlled concurrency at the 4-thread level, while the multiprocess server's behavior reflects uncontrolled process explosion.

#### IV) Conclusion

This test decisively demonstrates that controlled parallelism (thread pool) vastly outperforms uncontrolled parallelism (fork-per-request) under realistic concurrent load. The multiprocess approach's simplicity becomes a critical liability when request arrival rate exceeds processing capacity.

### Test 5: One, single, big request

This (and the following) test evaluates how each server implementation handles a single, computationally intensive request with no concurrency involved, evaluating the **pure processing overhead** of each architecture. This isolates the pure overhead costs of each architecture without any parallelism benefits.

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

With only a single request, there is **no opportunity for inter-request parallelism**, so this **test reveals the pure overhead of each architecture**. The synchronous server and multithreaded server perform nearly identically (3765ms vs 3772ms, a difference of only 7ms or 0.2%). This negligible difference demonstrates that **the thread pool architecture, once initialized, adds minimal overhead** when actually processing work.

The multiprocess server is slower at 3852ms, representing a 2.3% **overhead** (87ms) compared to the baseline. This overhead stems from the `fork()` system call, which **must copy the parent process's memory space and create a new process**, and the subsequent process **cleanup** via `exit()`.

On the figure above, we see the $\log_{10}$ of the request duration in milliseconds. We observe that the baseline server has the lowest duration, closely followed by the multithreaded server. The multiprocess server has the highest duration, due to the overhead of process creation and destruction. The logarithmic scale makes the differences appear more pronounced than they are in absolute terms, but the ordering clearly demonstrates that `fork()` imposes measurable costs even for a single connection.

#### IV) Conclusion

This test confirms that when parallelism is not needed, the synchronous approach has the lowest overhead, followed closely by the thread pool approach (whose initialization cost is amortized across many requests), with the fork-per-request approach trailing due to its per-connection overhead.

### Test 6: One, single, small request

This test examines the overhead of each architecture on a **single, extremely lightweight, request**. This represents a worst-case scenario for parallelization overhead, as the actual computation time is very short, making any architectural overhead highly visible.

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

![test 6 - request duration](performance/runs-on-vm/client-single-small/graphs/2_duration_histograms_overlay.png)

#### III) Analysis

With a 1000x reduction in difficulty compared to the previous test, the actual bruteforce computation now completes in approximately 5ms, making any architectural overhead highly visible. The synchronous server completes the request in 5.10ms, establishing the baseline for minimal overhead.

On the figure above, we see the $\log_{10}$ of the request duration in milliseconds. The baseline and multithreaded servers are essentially indistinguishable, while the multiprocess server is clearly separated, visually confirming its overhead penalty.

The multithreaded server achieves 5.05ms, which is actually **slightly _faster_** than the synchronous baseline. This counterintuitive result is within **measurement noise** for such short durations. Even though all three server implementations were **run on the same VM under similar conditions**, small variations in CPU load and OS scheduling can lead to minor differences in execution time, which become especially noticeable for very short tasks. This sub-millisecond variation (0.05ms difference) is **statistically insignificant** and should be considered **equivalent performance**.

The key takeaway is that the **thread pool adds no measurable overhead to request processing once initialized**.

The multiprocess server takes 9.23ms, representing an 81% overhead (4.13ms additional time) compared to the baseline. For this lightweight request where the actual computation takes ~5ms, the `fork()` overhead of ~4ms nearly **_doubles_ the response time**. This dramatically illustrates the multiprocess architecture's inefficiency for small, fast requests: the process creation and destruction costs become the dominant factor.

#### IV) Conclusion

This test definitively shows that the **thread pool architecture has no practical overhead for individual requests regardless of their size**, while the **fork-per-request approach imposes significant fixed costs** that make it **unsuitable for handling lightweight or rapidly-arriving requests**.

## 6. Conclusion

This experiment evaluated three server architectures for inter-request parallelism: a synchronous baseline, a fork-per-request multiprocess server, and a thread-pool-based multithreaded server. The results highlight several key trade-offs:

**Architecture Overhead:**

-   The synchronous baseline server has the lowest per-request overhead but cannot leverage multiple CPU cores
-   The multithreaded thread pool architecture adds virtually no overhead (~0-0.2%) to individual request processing while enabling parallelism
-   The fork-per-request multiprocess architecture imposes significant fixed overhead (2-81% depending on request size) due to process creation and destruction costs

**Parallelism Benefits:** When requests overlap in time (arrival rate exceeds processing rate), the parallel implementations provide substantial throughput improvements:

-   Tests 2 and 4 demonstrated 1.9-2.0x speedup when concurrent load was high
-   Test 3 showed that parallelism provides no benefit when requests don't overlap (0.6s delay, 0.6s processing time)

**Controlled vs. Uncontrolled Concurrency:** The most striking finding was the dramatic performance difference between controlled (thread pool) and uncontrolled (fork-per-request) parallelism:

-   Under high concurrent load (Test 4), the multiprocess server exhibited catastrophic latency degradation (11-23 seconds mean/max latency) due to process explosion
-   The thread pool maintained reasonable latency (1.3s mean) while achieving equivalent throughput by limiting concurrency to 4 active workers
-   This demonstrates that blindly spawning a process/thread per request can severely harm performance. Bounded concurrency is essential.

<!--
## Trade-offs summary

### Multiprocess Server (fork-per-request):

-   ✓ Simple to implement (minimal changes from synchronous version)
-   ✓ Complete process isolation (crashes don't affect other requests)
-   ✓ No shared state or synchronization complexity
-   ✓ Each process has independent memory space (no race conditions possible)
-   ✗ High per-request overhead (4-87ms depending on request size)
-   ✗ Catastrophic performance degradation under high load (18-20x latency increase)
-   ✗ Poor scalability (cannot handle hundreds of concurrent connections)
-   ✗ High memory usage (each process duplicates parent's memory)
-   ✗ Expensive context switching between many processes
-   Best for: Rarely-used services with strict isolation requirements, or systems where simplicity is paramount and performance is not critical

### Multithreaded Server (thread pool):

-   ✓ Near-zero per-request overhead once initialized
-   ✓ Excellent performance under high concurrent load
-   ✓ Bounded resource usage (never exceeds N worker threads)
-   ✓ Graceful handling of overload conditions (queuing)
-   ✓ Efficient scaling up to CPU core count
-   ✗ Complex implementation (requires thread-safe queue, mutexes, condition variables)
-   ✗ Shared memory requires careful synchronization (potential for race conditions)
-   ✗ Debugging can be more challenging due to non-deterministic thread scheduling
-   Best for: Production servers handling many concurrent requests, especially when request sizes vary

### Synchronous Server:

-   ✓ Simplest implementation (no concurrency primitives needed)
-   ✓ Lowest per-request overhead
-   ✓ Predictable, deterministic behavior
-   ✓ Easy to debug and reason about
-   ✗ Cannot utilize multiple CPU cores
-   ✗ Head-of-line blocking (slow requests delay all others)
-   ✗ Poor user experience under any concurrent load
-   Best for: Single-user applications, testing/debugging, or scenarios where requests truly must be serialized -->
