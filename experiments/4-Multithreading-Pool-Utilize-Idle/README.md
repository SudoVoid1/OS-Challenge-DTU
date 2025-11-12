# Multi-Threading Experiment

## 1. Question

Can we improve responsiveness and throughput by introducing a thread pool, and does chunking bruteforce tasks further improve performance under varying task priorities and request pacing?

## 2. Hypothesis

Using a thread pool will reduce queue buildup and improve latency under load. Chunking bruteforce tasks into smaller units will further improve responsiveness by enabling finer-grained scheduling and better thread utilization, especially when requests arrive rapidly and with mixed priorities.

## 3. Experiment Design

Three implementations were compared:

- **Baseline**: Single-threaded, handles one request at a time.
- **Thread Pool (No Chunking)**: Fixed-size pool of worker threads executing full bruteforce tasks.
- **Thread Pool (With Chunked Bruteforce Tasks)**: Tasks are split into smaller chunks and distributed across threads.

Each implementation was tested under three load scenarios:

- **Uniform Priority + High Delay**: All tasks have the same priority, and there are long delays between sending requests.
    - `run-client-uniform-priority-long-delay.sh`
- **Mixed Priority + Medium Delay**: Tasks have a range of priorities, and there are medium delays between sending requests.
    - `run-client-mixed-priority-medium-delay.sh`
- **High Priority Spread + Short Delay**: Tasks span all priority levels, and there are short delays between sending requests.
    - `run-client-highspread-priority-short-delay.sh`

Metrics recorded:

- **Queue Depth Over Time**: Number of tasks waiting in the queue.
- **Thread Idle Time**: Time each thread spent waiting for work.

## How the metrics were timed

- **Queue Depth Over Time**: Logged at each enqueue and dequeue event, recording the current queue size and timestamp. This captures how the backlog grows or shrinks throughout execution.

- **Thread Idle Time**: Each thread logs how long it waits for work between tasks. Idle duration is measured from the moment it starts waiting until it successfully dequeues a task.
- **Max Queue Depth**: xyz
- **Avg Thread Idle %**: xyz
---

## 4.1 Results (Thread Specific Performance)

### Uniform Priority + High Delay

| Metric                     | Baseline | Thread Pool | Thread Pool + Chunking |
|---------------------------|----------|-------------|-------------------------|
| Max Queue Depth             | N/A      | 1        | 298      |
| Avg Thread Idle (%)         | N/A      | 98.32%   | 86.73%   |

### Mixed Priority + Medium Delay

| Metric                     | Baseline | Thread Pool | Thread Pool + Chunking |
|---------------------------|----------|-------------|-------------------------|
| Max Queue Depth             | N/A      | 1        | 300      |
| Avg Thread Idle (%)         | N/A      | 88.80%   | 79.97%   |

### High Priority Spread + Short Delay

| Metric                     | Baseline | Thread Pool | Thread Pool + Chunking |
|---------------------------|----------|-------------|-------------------------|
| Max Queue Depth             | N/A      | 1        | 299      |
| Avg Thread Idle (%)         | N/A      | 74.34%   | 68.04%   |

---
## Visualizations (Threading Performance)

### Uniform Priority + High Delay

- **Queue Depth Over Time**
    - ![Image](image/uniformspread-queue-depth-comparison.png)

- **Thread Idle Time**
    - ![Image](image/uniformspread-idle-time-comparison.png)

### Mixed Priority + Medium Delay
**Note the baseline implemenation doesn't have any idle time or a queue, thus it stays at 0 throughout.**
- **Queue Depth Over Time**
    - ![Image](image/mixedspread-queue-depth-comparison.png)

- **Thread Idle Time**
    - ![Image](image/mixedspread-idle-time-comparison.png)

### High Priority Spread + Short Delay

- **Queue Depth Over Time**
    - ![Image](image/highspread-queue-depth-comparison.png)

- **Thread Idle Time**
    - ![Image](image/highspread-idle-time-comparison.png)

---

## 4.2 Results (Overall Score)

| Scenario                          | Baseline Score | Thread Pool Score | Chunked Score |
|----------------------------------|----------------|-------------------|----------------|
| Uniform Priority + High Delay    | 671535           | 667408              | 213087           |
| Mixed Priority + Medium Delay    | 1152384           | 1086554              | 331796           |
| High Priority Spread + Short Delay | 49082555         | 1738060              | 523880           |

---

## Visualizations (Overall Score)

### Weighted Latency Over Time

#### Baseline
- ![Image](image/baseline-weighted-latency.png)
- Notice that the y-axis is 10^8

#### Thread Pool (no chunking)
- ![Image](image/threadpool-no-chunk-weighted-latency.png)
- Notice that the y-axis is 10^7

#### Thread pool (with chunking)
- ![Image](image/threadpool-with-chunk-weighted-latency.png)
- Notice that the y-axis is 10^6

---

## 5. Analysis
- **Chunking bruteforce tasks vastly increased the depth of the queue**, however once a answer was found many tasks early exit the queue causing minimial overhead.
- **Chunking bruteforce tasks further improved responsiveness**, especially under short-delay, high-priority-spread conditions.
- **Thread idle time decreased** as request pacing increased, indicating better utilization.
- **Baseline performance degraded** under fast, heavy load due to its single-threaded bottleneck.
- **Chunking helped smooth out queue spikes**, suggesting better load distribution and fairness.

---

## 6. Conclusion

This experiment shows that introducing a thread pool significantly improves system responsiveness and throughput. By further breaking up bruteforce tasks into smaller chunks, thread ulitlization increased and request were able to be solved much faster. As such, the experiment shows that under short-delay, high-priority-spread conditions breaking up tasks into smaller chunks and completing them in the order of priority decreases the weighted latency. Although, even in high-delay, low-priority-spread scenarios, chunking introduces minimal overhead against the baseline implementation.
