#!/bin/bash

# Simple script to run a single test with a specific server
# Usage: ./run_single_test.sh <server_type> <test_name> [port]
#   server_type: fifo, priority, or preemptive
#   test_name: uniform, mixed, or highspread
#   port: optional port number (default: 5003)

set -e

SERVER_TYPE="${1:-fifo}"
TEST_NAME="${2:-uniform}"
PORT="${3:-5003}"

# Test configurations
case "$TEST_NAME" in
    uniform)
        SEED=3435245
        TOTAL=100
        START=0
        DIFFICULTY=30000000
        REP_PROB=0
        DELAY_US=600000
        LAMBDA=0
        ;;
    mixed)
        SEED=3435245
        TOTAL=100
        START=0
        DIFFICULTY=30000000
        REP_PROB=0
        DELAY_US=200000
        LAMBDA=1.0
        ;;
    highspread)
        SEED=3435245
        TOTAL=100
        START=0
        DIFFICULTY=30000000
        REP_PROB=0
        DELAY_US=100000
        LAMBDA=1.5
        ;;
    *)
        echo "Error: Unknown test name '$TEST_NAME'"
        echo "Valid test names: uniform, mixed, highspread"
        exit 1
        ;;
esac

SERVER_IP="${SERVER_IP:-192.168.101.10}"
CLIENT_PATH="${CLIENT_PATH:-/home/vagrant/os-challenge-common/arm64/bin/linux/client}"

SERVER_EXE="./server_${SERVER_TYPE}"

if [ ! -f "$SERVER_EXE" ]; then
    echo "Error: Server executable not found: $SERVER_EXE"
    echo "Please run 'make' first to build the servers."
    exit 1
fi

echo "Starting ${SERVER_TYPE} server on port ${PORT}..."
echo "Test: ${TEST_NAME}"
echo "Parameters: seed=${SEED}, total=${TOTAL}, difficulty=${DIFFICULTY}, delay=${DELAY_US}us, lambda=${LAMBDA}"
echo ""
echo "Press Ctrl+C to stop the server after the test completes"
echo ""

# Start server in background
"$SERVER_EXE" "$PORT" &
SERVER_PID=$!

# Wait for server to start
sleep 2

# Run client
if [ -f "$CLIENT_PATH" ]; then
    echo "Running client..."
    "$CLIENT_PATH" "$SERVER_IP" "$PORT" "$SEED" "$TOTAL" "$START" "$DIFFICULTY" "$REP_PROB" "$DELAY_US" "$LAMBDA"
    echo ""
    echo "Client test completed."
else
    echo "Error: Client not found at $CLIENT_PATH"
    echo "Please update CLIENT_PATH or run the client manually:"
    echo "$CLIENT_PATH $SERVER_IP $PORT $SEED $TOTAL $START $DIFFICULTY $REP_PROB $DELAY_US $LAMBDA"
fi

# Stop server
echo "Stopping server..."
kill $SERVER_PID 2>/dev/null || true
wait $SERVER_PID 2>/dev/null || true

echo "Done."

