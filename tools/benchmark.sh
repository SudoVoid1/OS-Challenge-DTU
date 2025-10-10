#!/bin/bash

# Benchmark script for OS Challenge experiments
# Usage: ./benchmark.sh <experiment_name> <server_binary> <num_runs>

if [ "$#" -ne 3 ]; then
    echo "Usage: $0 <experiment_name> <server_binary> <num_runs>"
    exit 1
fi

EXPERIMENT_NAME=$1
SERVER_BINARY=$2
NUM_RUNS=$3
PORT=8080

# Resolve repository root based on this script location
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"

# Create results directory under repo root
RESULTS_DIR="${REPO_ROOT}/results/${EXPERIMENT_NAME}"
mkdir -p "${RESULTS_DIR}"

# Timestamp for this benchmark session
TIMESTAMP=$(date +%Y%m%d_%H%M%S)
SESSION_DIR="${RESULTS_DIR}/${TIMESTAMP}"
mkdir -p "${SESSION_DIR}"

echo "=========================================="
echo "Benchmark: ${EXPERIMENT_NAME}"
echo "Server: ${SERVER_BINARY}"
echo "Runs: ${NUM_RUNS}"
echo "Results: ${SESSION_DIR}"
echo "=========================================="

# CSV header for aggregate results
echo "run,reliability,score,avg_latency,p50_latency,p95_latency,p99_latency,cpu_user,cpu_system,max_memory_kb,wall_time" > "${SESSION_DIR}/summary.csv"

for run in $(seq 1 ${NUM_RUNS}); do
    echo ""
    echo "--- Run ${run}/${NUM_RUNS} ---"
    
    RUN_DIR="${SESSION_DIR}/run_${run}"
    mkdir -p "${RUN_DIR}"
    
    # Start server with performance monitoring
    echo "Starting server..."
    /usr/bin/time -v ${SERVER_BINARY} ${PORT} > "${RUN_DIR}/server_stdout.txt" 2> "${RUN_DIR}/server_stderr.txt" &
    SERVER_PID=$!
    
    # Give server time to start
    sleep 1
    
    # Monitor server performance in background
    (
        while kill -0 ${SERVER_PID} 2>/dev/null; do
            # CPU and memory snapshot
            ps -p ${SERVER_PID} -o %cpu,%mem,rss,vsz,time >> "${RUN_DIR}/resource_usage.txt" 2>/dev/null
            sleep 0.5
        done
    ) &
    MONITOR_PID=$!
    
    # Run client - use the provided test configuration
    echo "Running client..."
    # Adjust these parameters based on run-client-milestone.sh or run-client-final.sh
    START_TIME=$(date +%s%3N)
    # <port> <seed> <total_requests> <start_id> <difficulty> <rep_prob_percent> <delay_us> <prio_lambda>
    ./client localhost ${PORT} 42 10 0 10000 0 0 0 > "${RUN_DIR}/client_output.txt" 2>&1
    CLIENT_EXIT=$?
    END_TIME=$(date +%s%3N)
    WALL_TIME=$((END_TIME - START_TIME))
    
    # Wait for server to finish
    wait ${SERVER_PID}
    
    # Stop monitor
    kill ${MONITOR_PID} 2>/dev/null
    wait ${MONITOR_PID} 2>/dev/null
    
    if [ ${CLIENT_EXIT} -ne 0 ]; then
        echo "WARNING: Client exited with code ${CLIENT_EXIT}"
    fi
    
    # Parse client output for metrics
    RELIABILITY=$(grep -oP 'Reliability: \K[0-9.]+' "${RUN_DIR}/client_output.txt" || echo "0")
    SCORE=$(grep -oP 'Score: \K[0-9.]+' "${RUN_DIR}/client_output.txt" || echo "999999")
    
    # Extract time statistics from /usr/bin/time
    CPU_USER=$(grep "User time" "${RUN_DIR}/server_stderr.txt" | awk '{print $4}')
    CPU_SYSTEM=$(grep "System time" "${RUN_DIR}/server_stderr.txt" | awk '{print $4}')
    MAX_MEM=$(grep "Maximum resident set" "${RUN_DIR}/server_stderr.txt" | awk '{print $6}')
    
    # Parse latencies from client output (requires custom parsing)
    python3 "${REPO_ROOT}/tools/parse_latencies.py" "${RUN_DIR}/client_output.txt" "${RUN_DIR}/latencies.csv"
    
    # Calculate latency percentiles
    if [ -f "${RUN_DIR}/latencies.csv" ]; then
    LATENCY_STATS=$(python3 "${REPO_ROOT}/tools/calculate_percentiles.py" "${RUN_DIR}/latencies.csv")
        AVG_LATENCY=$(echo $LATENCY_STATS | cut -d',' -f1)
        P50_LATENCY=$(echo $LATENCY_STATS | cut -d',' -f2)
        P95_LATENCY=$(echo $LATENCY_STATS | cut -d',' -f3)
        P99_LATENCY=$(echo $LATENCY_STATS | cut -d',' -f4)
    else
        AVG_LATENCY="N/A"
        P50_LATENCY="N/A"
        P95_LATENCY="N/A"
        P99_LATENCY="N/A"
    fi
    
    echo "${run},${RELIABILITY},${SCORE},${AVG_LATENCY},${P50_LATENCY},${P95_LATENCY},${P99_LATENCY},${CPU_USER},${CPU_SYSTEM},${MAX_MEM},${WALL_TIME}" >> "${SESSION_DIR}/summary.csv"
    
    echo "Run ${run} complete: Reliability=${RELIABILITY}%, Score=${SCORE}"
done

echo ""
echo "=========================================="
echo "Benchmark complete!"
echo "Results saved to: ${SESSION_DIR}"
echo "=========================================="

# Generate summary statistics
python3 "${REPO_ROOT}/tools/generate_report.py" "${SESSION_DIR}"