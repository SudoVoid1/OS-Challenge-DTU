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

### 5.1 Running the Servers

**On Server VM:**

```bash
cd experiments/5-priority

# Option 1: Run directly
./server_fifo 5003
# Or
./server_priority 5003
# Or
./server_preemptive 5003

# Option 2: Use test script
chmod +x test.sh
./test.sh fifo 5003
./test.sh priority 5003
./test.sh preemptive 5003
```

### 5.2 Running the Client

**On Client VM:**

First, get the server IP:
```bash
# On server VM
hostname -I
# Example output: 192.168.101.10
```

Then run the client:
```bash
cd ~/os-challenge-common/arm64/bin/linux

SERVER_IP=192.168.101.10  # Replace with actual IP
PORT=5003

# Test 1: Uniform Priority (all same priority)
./client $SERVER_IP $PORT 3435245 100 0 30000000 0 600000 0

# Test 2: Mixed Priority Spread
./client $SERVER_IP $PORT 3435245 100 0 30000000 0 200000 1.0

# Test 3: High Priority Spread
./client $SERVER_IP $PORT 3435245 100 0 30000000 0 100000 1.5
```

### 5.3 Client Parameters

The client command format is:
```
./client <hostname> <port> <seed> <total> <start> <difficulty> <rep> <delay> <lambda>
```

Key parameters for this experiment:
- **total**: Number of requests (e.g., 100)
- **difficulty**: Search range size (e.g., 30000000)
- **delay**: Delay between requests in microseconds (e.g., 600000 = 600ms)
- **lambda**: Priority distribution parameter
  - `0` = Uniform priority (all priority 1)
  - `1.0` = Mixed priority spread
  - `1.5` = High priority spread (more high priorities)

### 5.4 Collecting Results

Save client output to files for comparison:

```bash
# On Client VM
./client $SERVER_IP $PORT 3435245 100 0 30000000 0 600000 0 > fifo_uniform.log 2>&1
./client $SERVER_IP $PORT 3435245 100 0 30000000 0 600000 0 > priority_uniform.log 2>&1
./client $SERVER_IP $PORT 3435245 100 0 30000000 0 600000 0 > preemptive_uniform.log 2>&1
```

### 5.5 Key Metrics to Extract

From the client output, extract:
1. **Score** (weighted latency) - Primary metric (lower is better)
2. **Reliability** - Must be 100%
3. **Average latency** - Overall mean latency
4. **High-priority latency** - Average for priority ≥ 8
5. **Low-priority latency** - Average for priority ≤ 8
6. **Priority distribution** - Count of requests per priority level

### 5.6 Troubleshooting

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

_Results section to be filled in after testing._

---

## 7. Analysis

_Analysis section to be filled in after testing._

---

## 8. Conclusion

_Conclusion section to be filled in after testing._
