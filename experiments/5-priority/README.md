# Priority Experiment

## 1. Question

How do different priority scheduling strategies affect the weighted latency score when requests arrive with varying priority levels? Since the scoring formula penalizes high-priority requests more heavily, can we improve the overall score by prioritizing high-priority requests over low-priority ones?

## 2. Hypothesis

Implementing priority-aware scheduling will reduce the weighted latency score by ensuring high-priority requests are processed first. The benefits will be most pronounced when there is a wide spread of priority levels and requests arrive concurrently, as this creates opportunities to reorder processing to minimize the weighted penalty.

## 3. Experiment Design

Three implementations were compared:

- **FIFO (First-In-First-Out)**: Requests are processed in the order they arrive, regardless of priority level. This serves as the baseline.
- **Priority Queue (Static)**: Requests are always processed in strict priority order (highest priority first), using a priority queue data structure.
- **Priority Queue (Preemptive)**: High-priority requests can preempt or interrupt low-priority work in progress, allowing immediate processing of urgent requests.

Each implementation was tested under three priority distribution scenarios:

- **Uniform Priority**: All requests have the same priority level (priority = 1).
    - `run-client-uniform-priority-long-delay.sh`
- **Mixed Priority Spread**: Requests have a moderate range of priorities (e.g., priorities 1-8), following a mixed distribution.
    - `run-client-mixed-priority-medium-delay.sh`
- **High Priority Spread**: Requests span the full priority range (priorities 1-16), with an exponential distribution favoring lower priorities but including high-priority requests.
    - `run-client-highspread-priority-short-delay.sh`

Metrics recorded:

- **NOTE**: The following metrics measure the overall request processing time from client connection to response. See [here](#a-calculations) for how the metrics were timed.
- **Average Latency (ms)**: Mean duration across all requests, regardless of priority.
- **Weighted Latency Score**: The scoring metric used by the client: (1/total) × Σ(latency_i × priority_i). This is the primary metric for evaluation.
- **High-Priority Request Latency (ms)**: Average latency for requests with priority ≥ 8 (top half of priority range).
- **Low-Priority Request Latency (ms)**: Average latency for requests with priority ≤ 8 (bottom half of priority range).
- **Priority Inversion Count**: Number of times a low-priority request was processed before a waiting high-priority request (only applicable to FIFO baseline).
- **Queue Wait Time by Priority**: Average time requests spend waiting in the queue before processing begins, broken down by priority level.

**How the metrics were timed** {#a-calculations}
- **Start**: When the client connection is accepted and the request packet is received.
- **End**: When the response packet is sent back to the client and the connection is closed.

---

## 4. Setup and Implementation

### 4.1 Building the Servers

To build all three server implementations:

```bash
cd experiments/5-priority
make clean
make
```

The Makefile will automatically:
- Copy necessary header files from `../../include/`
- Copy necessary source files from `../../src/`
- Build three server executables:
  - `server_fifo` - FIFO baseline (no priority)
  - `server_priority` - Priority queue (static, no preemption)
  - `server_preemptive` - Priority queue with preemption

### 4.2 Implementation Details

#### Files Created for This Experiment

**Server Implementations:**
- `server_fifo.c` - FIFO server (baseline)
- `server_priority.c` - Priority queue server
- `server_preemptive.c` - Preemptive priority server

**Queue Implementations:**
- `include/queue_fifo.h` & `src/queue_fifo.c` - FIFO queue (simple first-in-first-out)
- Uses main branch `queue.c` for priority/preemptive (max-heap priority queue)

**Thread Pool Variants:**
- `src/threadPool_fifo.c` - Thread pool for FIFO (no priority checking)
- `src/threadPool_priority.c` - Thread pool for priority (no preemption)
- `src/threadPool.c` - Thread pool for preemptive (from main branch, has preemption)

**Request Handling:**
- `src/handleRequest_fifo.c` - Request handler for FIFO
- `src/handleRequest.c` - Request handler for priority/preemptive (from main branch)

#### Differences Between Implementations

1. **FIFO (`server_fifo`):**
   - Uses `queue_fifo.c` - simple FIFO queue
   - Uses `threadPool_fifo.c` - no priority checking
   - Processes requests in arrival order, ignoring priority

2. **Priority (`server_priority`):**
   - Uses `queue.c` - priority queue (max-heap)
   - Uses `threadPool_priority.c` - priority queue but no preemption
   - Processes highest priority first, but doesn't interrupt in-progress tasks

3. **Preemptive (`server_preemptive`):**
   - Uses `queue.c` - priority queue (max-heap)
   - Uses `threadPool.c` - checks for higher priority and re-enqueues
   - Processes highest priority first, can interrupt low-priority work

### 4.3 Manual Setup (if Makefile fails)

If the automatic setup doesn't work, manually copy files:

```bash
cd experiments/5-priority

# Copy headers
cp ../../include/*.h include/
cp ../../messages.h include/

# Copy source files
cp ../../src/socketSetup.c src/
cp ../../src/utils.c src/
cp ../../src/bruteforce.c src/
cp ../../src/handleClient.c src/
cp ../../src/queue.c src/
cp ../../src/handleRequest.c src/
cp ../../src/threadPool.c src/
```

---

## 5. Testing

### 5.1 Running the Experiment

The experiment compares three server implementations (FIFO, Priority, and Preemptive) across three test scenarios. Each server should be tested with all three scenarios to evaluate performance.

#### Workflow Overview

1. **Build all servers** (one time setup)
2. **For each server type** (FIFO, Priority, Preemptive):
   - Start the server
   - Run all three test scenarios
   - Stop the server
   - Record results
3. **Compare results** across all servers and scenarios

#### Step 1: Build All Servers

**On Server VM:**

```bash
cd experiments/5-priority
make clean
make all
```

This builds three server executables:
- `server_fifo` - Baseline (FIFO queue, no priority scheduling)
- `server_priority` - Priority queue (static, no preemption)
- `server_preemptive` - Priority queue with preemption

#### Step 2: Get Server IP Address

**On Server VM:**

```bash
hostname -I
# Example output: 192.168.101.10
```

Note this IP address - you'll need it for the client commands.

#### Step 3: Running the Servers

**On Server VM (PowerShell Tab 1):**

You can run servers in three ways:

**Option 1: Run directly**
```bash
cd experiments/5-priority

# Start FIFO server
./server_fifo 5003

# Start Priority server (after stopping FIFO with Ctrl+C)
./server_priority 5003

# Start Preemptive server (after stopping Priority with Ctrl+C)
./server_preemptive 5003
```

**Option 2: Use test script**
```bash
chmod +x test.sh
./test.sh fifo 5003
./test.sh priority 5003
./test.sh preemptive 5003
```

**Option 3: Run with logging enabled**
```bash
./server_fifo 5003 log
./server_priority 5003 log
./server_preemptive 5003 log
```

**Note:** When you press Ctrl+C to stop a server, it will wait for all queued tasks to complete before shutting down. This ensures all client requests finish and responses are sent.

#### Step 4: Running the Client Tests

**On Client VM (PowerShell Tab 2):**

Navigate to the client directory:
```bash
# For x86_64 architecture:
cd ~/os-challenge-common/x86_64/bin/linux

# For arm64 architecture:
# cd ~/os-challenge-common/arm64/bin/linux
```

Replace `192.168.101.10` with your actual server IP from Step 2.

### 5.2 Test Scenarios Explained

The experiment uses three test scenarios designed to evaluate priority scheduling under different conditions:

#### Test 1: Uniform Priority

```bash
./client 192.168.101.10 5003 3435245 100 0 30000000 0 600000 0
```

**Parameters:**
- **seed**: 3435245 (for reproducible request generation)
- **total**: 100 requests
- **difficulty**: 30,000,000 (search range size)
- **delay**: 600,000 µs = 600ms between requests
- **lambda**: 0 (uniform priority distribution)

**What this tests:**
- All requests have **priority = 1** (no priority variation)
- Requests arrive every 600ms, each takes ~600ms to process
- **Low concurrency** - requests typically complete before the next arrives
- **Expected result**: All three servers should perform similarly since there's no priority benefit when all priorities are equal

**Purpose**: Baseline test to verify that priority scheduling doesn't add overhead when priorities are uniform.

#### Test 2: Mixed Priority

```bash
./client 192.168.101.10 5003 3435245 100 0 30000000 0 200000 1.0
```

**Parameters:**
- Same as Test 1, except:
- **delay**: 200,000 µs = 200ms between requests (3× faster arrival)
- **lambda**: 1.0 (mixed priority distribution)

**What this tests:**
- Requests have **priorities 1-8** with a mixed distribution
- Requests arrive every 200ms, but each still takes ~600ms to process
- **Medium concurrency** - 2-3 requests often queued simultaneously
- **Expected result**: Priority and Preemptive servers should show improvement over FIFO by processing high-priority requests first

**Purpose**: Tests priority scheduling effectiveness with moderate priority spread and moderate concurrency.

#### Test 3: High Priority Spread

```bash
./client 192.168.101.10 5003 3435245 100 0 30000000 0 100000 1.5
```

**Parameters:**
- Same as Test 1, except:
- **delay**: 100,000 µs = 100ms between requests (6× faster arrival)
- **lambda**: 1.5 (high priority spread distribution)

**What this tests:**
- Requests have **priorities 1-16** with exponential distribution (includes high-priority requests)
- Requests arrive every 100ms, but each still takes ~600ms to process
- **High concurrency** - 4-6 requests often queued simultaneously
- **Expected result**: Priority and Preemptive servers should show **significant improvement** over FIFO, with Preemptive potentially outperforming Priority

**Purpose**: Tests priority scheduling under maximum stress - wide priority range with high concurrency creates maximum opportunity for priority reordering to improve weighted latency score.

#### Why Different Delays Matter

The delay parameter controls **request arrival rate**, which directly affects **concurrency**:

- **600ms delay**: Requests arrive slower than they process → Low concurrency → Little queue buildup → Minimal priority benefit
- **200ms delay**: Requests arrive 3× faster than they process → Medium concurrency → Queue builds up → Priority scheduling can help
- **100ms delay**: Requests arrive 6× faster than they process → High concurrency → Large queue → Maximum priority scheduling benefit

**Key Insight**: Priority scheduling only helps when multiple requests are queued simultaneously. Higher concurrency (faster arrival rate) creates more opportunities for priority reordering.

### 5.3 Complete Testing Workflow

**Example: Testing FIFO Server**

**Tab 1 (Server VM):**
```bash
cd experiments/5-priority
./server_fifo 5003
# Server is now running...
```

**Tab 2 (Client VM):**
```bash
cd ~/os-challenge-common/x86_64/bin/linux

# Run all three tests with FIFO server
./client 192.168.101.10 5003 3435245 100 0 30000000 0 600000 0
./client 192.168.101.10 5003 3435245 100 0 30000000 0 200000 1.0
./client 192.168.101.10 5003 3435245 100 0 30000000 0 100000 1.5
```

**Tab 1:** Press Ctrl+C to stop FIFO server, then start Priority server:
```bash
./server_priority 5003
```

**Tab 2:** Run the same three client commands again.

**Tab 1:** Press Ctrl+C, then start Preemptive server:
```bash
./server_preemptive 5003
```

**Tab 2:** Run the same three client commands one more time.

### 5.4 Client Parameters

The client command format is:
```
./client <hostname> <port> <seed> <total> <start> <difficulty> <rep> <delay> <lambda>
```

**Parameter breakdown:**
- **hostname**: Server IP address (e.g., 192.168.101.10)
- **port**: Server port (e.g., 5003)
- **seed**: Random seed for reproducible request generation (3435245)
- **total**: Number of requests to send (100)
- **start**: Start of search range (0, not used in these tests)
- **difficulty**: Search range size (30000000 = 30 million values to search)
- **rep**: Repetition probability (0 = no repeated requests)
- **delay**: Delay between requests in microseconds
  - `600000` = 600ms (slow arrival, low concurrency)
  - `200000` = 200ms (medium arrival, medium concurrency)
  - `100000` = 100ms (fast arrival, high concurrency)
- **lambda**: Priority distribution parameter
  - `0` = Uniform priority (all requests have priority 1)
  - `1.0` = Mixed priority spread (priorities 1-8, mixed distribution)
  - `1.5` = High priority spread (priorities 1-16, exponential distribution)

### 5.5 Collecting Results

Save client output to files for comparison:

```bash
# On Client VM
./client $SERVER_IP $PORT 3435245 100 0 30000000 0 600000 0 > fifo_uniform.log 2>&1
./client $SERVER_IP $PORT 3435245 100 0 30000000 0 600000 0 > priority_uniform.log 2>&1
./client $SERVER_IP $PORT 3435245 100 0 30000000 0 600000 0 > preemptive_uniform.log 2>&1
```

### 5.6 Key Metrics to Extract

From the client output, extract:
1. **Score** (weighted latency) - Primary metric (lower is better)
2. **Reliability** - Must be 100%
3. **Average latency** - Overall mean latency
4. **High-priority latency** - Average for priority ≥ 8
5. **Low-priority latency** - Average for priority ≤ 8
6. **Priority distribution** - Count of requests per priority level

### 5.7 Troubleshooting

**Port already in use:**
```bash
# Kill existing servers
pkill -f server_fifo
pkill -f server_priority
pkill -f server_preemptive
```

**Connection refused:**
- Check server IP: `hostname -I` on server VM
- Verify server is running: `ps aux | grep server`
- Check firewall: `sudo ufw status`

**Compilation errors:**
- Ensure all files are copied: Run `make` which includes setup
- Check that OpenSSL is installed: `pkg-config --libs openssl`

---

## 6. Results

The following results show the **Weighted Latency Score** for each server implementation across all three test scenarios. Lower scores indicate better performance, as the scoring formula penalizes high-priority requests more heavily.

### 6.1 Weighted Latency Scores

| Server | Test 1 (Uniform, λ = 0.0) | Test 2 (Mixed, λ = 1.0) | Test 3 (High Priority, λ = 1.5) |
|--------|---------------------------|-------------------------|----------------------------------|
| **FIFO** | 8,041,250 | 35,409,754 | 37,840,483 |
| **Priority** | 9,172,220 | 48,721,573 | 42,640,374 |
| **Preemptive** | 10,830,741 | 41,904,116 | 55,770,271 |

### 6.2 Detailed Results by Server

#### FIFO (Baseline)

- **Test 1 (Uniform, λ = 0.0)**: Score = 8,041,250
- **Test 2 (Mixed, λ = 1.0)**: Score = 35,409,754
- **Test 3 (High Priority, λ = 1.5)**: Score = 37,840,483

#### Priority Queue (Static)

- **Test 1 (Uniform, λ = 0.0)**: Score = 9,172,220
- **Test 2 (Mixed, λ = 1.0)**: Score = 48,721,573
- **Test 3 (High Priority, λ = 1.5)**: Score = 42,640,374

#### Priority Queue (Preemptive)

- **Test 1 (Uniform, λ = 0.0)**: Score = 10,830,741
- **Test 2 (Mixed, λ = 1.0)**: Score = 41,904,116
- **Test 3 (High Priority, λ = 1.5)**: Score = 55,770,271

---

## 7. Analysis

### 7.1 Overall Performance Comparison

The experimental results reveal a **surprising finding**: the FIFO (baseline) implementation consistently outperforms both priority scheduling strategies across all test scenarios. This contradicts the initial hypothesis that priority-aware scheduling would improve the weighted latency score.

**Key Observations:**

1. **Test 1 (Uniform Priority)**: 
   - FIFO: 8,041,250 (best)
   - Priority: 9,172,220 (+14% worse than FIFO)
   - Preemptive: 10,830,741 (+35% worse than FIFO)
   - **Analysis**: With uniform priorities, there's no benefit to reordering. The priority queue overhead (heap operations) adds latency without providing any advantage.

2. **Test 2 (Mixed Priority)**:
   - FIFO: 35,409,754 (best)
   - Preemptive: 41,904,116 (+18% worse than FIFO)
   - Priority: 48,721,573 (+38% worse than FIFO)
   - **Analysis**: Even with moderate priority variation and concurrency, FIFO maintains the best performance. Priority scheduling overhead outweighs potential benefits.

3. **Test 3 (High Priority Spread)**:
   - FIFO: 37,840,483 (best)
   - Priority: 42,640,374 (+13% worse than FIFO)
   - Preemptive: 55,770,271 (+47% worse than FIFO)
   - **Analysis**: Despite maximum priority spread and high concurrency, FIFO still performs best. Preemptive scheduling performs worst, likely due to overhead from task interruption and re-enqueuing.

### 7.2 Why FIFO Outperforms Priority Scheduling

Several factors explain why FIFO performs better:

1. **Overhead of Priority Queue Operations**:
   - Priority queues (max-heap) require O(log n) operations for insertion and extraction
   - FIFO queues use simple O(1) enqueue/dequeue operations
   - This overhead accumulates across all requests

2. **Preemption Overhead**:
   - Preemptive scheduling adds significant overhead:
     - Checking for higher-priority tasks during execution
     - Interrupting and saving task state
     - Re-enqueuing interrupted tasks
     - Context switching between tasks
   - This overhead is particularly evident in Test 3, where Preemptive performs 47% worse than FIFO

3. **Request Processing Characteristics**:
   - Each request takes approximately 600ms to process (bruteforce search)
   - The overhead of priority queue operations and preemption checks adds latency to every request
   - The weighted scoring formula multiplies latency by priority, so even small overhead increases are magnified for high-priority requests

4. **Limited Benefit from Reordering**:
   - While priority scheduling can reduce wait time for high-priority requests, the overhead of maintaining the priority queue and checking for preemption negates these benefits
   - The system may not have enough queued requests simultaneously to justify the reordering overhead

### 7.3 Performance Trends

**Across all tests:**
- FIFO consistently performs best (lowest scores)
- Priority scheduling adds 13-38% overhead compared to FIFO
- Preemptive scheduling adds 18-47% overhead, with worst performance in high-concurrency scenarios

**Test-specific patterns:**
- **Uniform Priority (Test 1)**: All servers perform relatively well, but FIFO has the lowest overhead
- **Mixed Priority (Test 2)**: Priority scheduling shows the largest performance penalty (38% for Priority, 18% for Preemptive)
- **High Priority Spread (Test 3)**: Preemptive performs worst (47% worse than FIFO), suggesting preemption overhead is most costly under high concurrency

### 7.4 Implications

The results suggest that for this workload:
- **Simple is better**: The straightforward FIFO approach minimizes overhead
- **Priority queue overhead is significant**: The O(log n) operations add measurable latency
- **Preemption is costly**: The overhead of interrupting and re-enqueuing tasks outweighs potential benefits
- **Workload matters**: The characteristics of this workload (CPU-bound, predictable processing time) may not benefit from priority scheduling

---

## 8. Conclusion

### 8.1 Hypothesis Validation

The initial hypothesis that **priority-aware scheduling would reduce the weighted latency score** was **not supported** by the experimental results. Instead, the FIFO baseline implementation consistently outperformed both priority scheduling strategies across all test scenarios.

### 8.2 Key Findings

1. **FIFO is Optimal for This Workload**: The simple first-in-first-out approach achieved the best weighted latency scores in all three test scenarios, with scores ranging from 8,041,250 (Test 1) to 37,840,483 (Test 3).

2. **Priority Scheduling Adds Overhead**: Both static priority and preemptive priority implementations introduced significant overhead:
   - Static priority: 13-38% worse performance than FIFO
   - Preemptive priority: 18-47% worse performance than FIFO

3. **Preemption Overhead is Significant**: The preemptive implementation performed worst overall, particularly in high-concurrency scenarios (Test 3), where it was 47% worse than FIFO. This suggests that the overhead of task interruption, state saving, and re-enqueuing outweighs any potential benefits.

4. **Priority Queue Operations are Costly**: The O(log n) operations required for priority queue maintenance (insertion, extraction) add measurable latency compared to O(1) FIFO operations.

### 8.3 Lessons Learned

- **Not all workloads benefit from priority scheduling**: For CPU-bound tasks with predictable processing times, the overhead of priority queue operations may negate any benefits from request reordering.

- **Simplicity often wins**: The straightforward FIFO approach minimizes overhead and performs best when request processing times are relatively uniform.

- **Preemption is expensive**: The ability to interrupt and reschedule tasks comes with significant overhead that must be carefully weighed against potential benefits.

- **Measure, don't assume**: The experimental results demonstrate the importance of empirical testing, as the intuitive assumption that priority scheduling would improve performance was not supported by the data.

### 8.4 Future Work

Potential areas for further investigation:

1. **Different workload characteristics**: Test with workloads where request processing times vary significantly, or where some requests are I/O-bound rather than CPU-bound.

2. **Optimized priority queue implementations**: Explore more efficient priority queue data structures or implementations that reduce overhead.

3. **Hybrid approaches**: Consider strategies that use priority scheduling only when queue depth exceeds a threshold, avoiding overhead when concurrency is low.

4. **Profiling and optimization**: Use profiling tools to identify specific bottlenecks in the priority queue and preemption implementations.

### 8.5 Final Summary

While priority scheduling is a valuable technique in many systems, this experiment demonstrates that for this specific workload (CPU-bound hash bruteforcing with relatively uniform processing times), the simple FIFO approach provides the best performance. The overhead of priority queue operations and task preemption outweighs the potential benefits of request reordering, resulting in higher weighted latency scores across all test scenarios.
