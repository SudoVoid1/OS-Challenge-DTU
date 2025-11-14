#!/bin/bash

# Experiment 5: Priority Scheduling - Test Runner
# This script builds all servers, runs test scenarios, and compares results

set -e  # Exit on error

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Configuration
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
RESULTS_DIR="${SCRIPT_DIR}/results"
LOG_DIR="${RESULTS_DIR}/logs"
PORT=5003
SERVER_IP="${SERVER_IP:-192.168.101.10}"  # Default, can be overridden

# Client configuration (adjust paths as needed)
CLIENT_PATH="${CLIENT_PATH:-/home/vagrant/os-challenge-common/arm64/bin/linux/client}"
if [ ! -f "$CLIENT_PATH" ]; then
    CLIENT_PATH="${CLIENT_PATH:-../../common/arm64/bin/linux/client}"
fi

# Test scenarios: name, seed, total, start, difficulty, rep_prob, delay_us, lambda
declare -a TEST_SCENARIOS=(
    "uniform:3435245:100:0:30000000:0:600000:0"
    "mixed:3435245:100:0:30000000:0:200000:1.0"
    "highspread:3435245:100:0:30000000:0:100000:1.5"
)

# Server types
declare -a SERVERS=("fifo" "priority" "preemptive")

# Create results directory
mkdir -p "$RESULTS_DIR" "$LOG_DIR"

echo -e "${BLUE}========================================${NC}"
echo -e "${BLUE}Experiment 5: Priority Scheduling${NC}"
echo -e "${BLUE}========================================${NC}"
echo ""

# Step 1: Build all servers
echo -e "${YELLOW}Step 1: Building servers...${NC}"
cd "$SCRIPT_DIR"
make clean > /dev/null 2>&1 || true
if ! make all; then
    echo -e "${RED}Error: Failed to build servers${NC}"
    exit 1
fi
echo -e "${GREEN}✓ All servers built successfully${NC}"
echo ""

# Function to extract metrics from client output
extract_metrics() {
    local log_file="$1"
    local output_file="$2"
    
    # Extract key metrics (adjust patterns based on actual client output format)
    {
        echo "=== Metrics from $(basename "$log_file") ==="
        grep -i "score" "$log_file" || echo "Score: N/A"
        grep -i "reliability" "$log_file" || echo "Reliability: N/A"
        grep -i "average.*latency" "$log_file" || echo "Average Latency: N/A"
        grep -i "total.*time" "$log_file" || echo "Total Time: N/A"
        echo ""
    } > "$output_file"
}

# Function to run a single test
run_test() {
    local server_type="$1"
    local test_name="$2"
    local seed="$3"
    local total="$4"
    local start="$5"
    local difficulty="$6"
    local rep_prob="$7"
    local delay_us="$8"
    local lambda="$9"
    
    local server_exe="./server_${server_type}"
    local log_file="${LOG_DIR}/${server_type}_${test_name}.log"
    local metrics_file="${LOG_DIR}/${server_type}_${test_name}_metrics.txt"
    
    echo -e "  ${BLUE}Running ${server_type} server with ${test_name} scenario...${NC}"
    
    # Start server in background
    "$server_exe" "$PORT" > "${log_file}.server" 2>&1 &
    local server_pid=$!
    
    # Wait for server to start
    sleep 2
    
    # Run client
    if [ -f "$CLIENT_PATH" ]; then
        "$CLIENT_PATH" "$SERVER_IP" "$PORT" "$seed" "$total" "$start" "$difficulty" "$rep_prob" "$delay_us" "$lambda" > "$log_file" 2>&1
    else
        echo -e "    ${YELLOW}Warning: Client not found at $CLIENT_PATH${NC}"
        echo -e "    ${YELLOW}Please run client manually:${NC}"
        echo -e "    ${YELLOW}$CLIENT_PATH $SERVER_IP $PORT $seed $total $start $difficulty $rep_prob $delay_us $lambda${NC}"
        # Create a placeholder log
        echo "Client not found - please run manually" > "$log_file"
    fi
    
    # Stop server
    kill $server_pid 2>/dev/null || true
    wait $server_pid 2>/dev/null || true
    
    # Extract metrics
    extract_metrics "$log_file" "$metrics_file"
    
    echo -e "    ${GREEN}✓ Completed${NC}"
}

# Step 2: Run all tests
echo -e "${YELLOW}Step 2: Running test scenarios...${NC}"
echo ""

for scenario in "${TEST_SCENARIOS[@]}"; do
    IFS=':' read -r test_name seed total start difficulty rep_prob delay_us lambda <<< "$scenario"
    
    echo -e "${BLUE}Test Scenario: ${test_name}${NC}"
    echo "  Parameters: seed=$seed, total=$total, difficulty=$difficulty, delay=${delay_us}us, lambda=$lambda"
    
    for server in "${SERVERS[@]}"; do
        run_test "$server" "$test_name" "$seed" "$total" "$start" "$difficulty" "$rep_prob" "$delay_us" "$lambda"
    done
    
    echo ""
done

# Step 3: Generate comparison report
echo -e "${YELLOW}Step 3: Generating comparison report...${NC}"

REPORT_FILE="${RESULTS_DIR}/comparison_report.txt"
{
    echo "=========================================="
    echo "Experiment 5: Priority Scheduling Results"
    echo "=========================================="
    echo ""
    echo "Generated: $(date)"
    echo ""
    
    for scenario in "${TEST_SCENARIOS[@]}"; do
        IFS=':' read -r test_name seed total start difficulty rep_prob delay_us lambda <<< "$scenario"
        
        echo "=========================================="
        echo "Test Scenario: ${test_name}"
        echo "=========================================="
        echo "Parameters:"
        echo "  Seed: $seed"
        echo "  Total Requests: $total"
        echo "  Difficulty: $difficulty"
        echo "  Delay: ${delay_us}us"
        echo "  Lambda (Priority Distribution): $lambda"
        echo ""
        
        for server in "${SERVERS[@]}"; do
            metrics_file="${LOG_DIR}/${server}_${test_name}_metrics.txt"
            if [ -f "$metrics_file" ]; then
                echo "--- ${server} Server ---"
                cat "$metrics_file"
                echo ""
            fi
        done
    done
    
    echo "=========================================="
    echo "Detailed logs are available in: $LOG_DIR"
    echo "=========================================="
    
} > "$REPORT_FILE"

echo -e "${GREEN}✓ Report generated: $REPORT_FILE${NC}"
echo ""

# Step 4: Summary
echo -e "${YELLOW}Step 4: Summary${NC}"
echo -e "${GREEN}All tests completed!${NC}"
echo ""
echo "Results directory: $RESULTS_DIR"
echo "Logs directory: $LOG_DIR"
echo "Comparison report: $REPORT_FILE"
echo ""
echo -e "${BLUE}To view the report:${NC}"
echo "  cat $REPORT_FILE"
echo ""
echo -e "${BLUE}To view individual test logs:${NC}"
echo "  ls -lh $LOG_DIR"
echo ""

# Optional: Try to extract and display key metrics in a table format
echo -e "${YELLOW}Quick Summary (if metrics available):${NC}"
echo ""

for scenario in "${TEST_SCENARIOS[@]}"; do
    IFS=':' read -r test_name seed total start difficulty rep_prob delay_us lambda <<< "$scenario"
    
    echo -e "${BLUE}${test_name} scenario:${NC}"
    printf "%-12s" "Server"
    
    # Try to extract score from logs
    for server in "${SERVERS[@]}"; do
        log_file="${LOG_DIR}/${server}_${test_name}.log"
        if [ -f "$log_file" ]; then
            score=$(grep -i "score" "$log_file" | head -1 | grep -oE '[0-9]+\.[0-9]+' | head -1 || echo "N/A")
            printf "  %-15s" "${server}: ${score}"
        else
            printf "  %-15s" "${server}: N/A"
        fi
    done
    echo ""
done

echo ""
echo -e "${GREEN}Experiment complete!${NC}"

