#!/bin/bash

# Test script for Experiment 5
# Usage: ./test.sh <server_type> <port>
# server_type: fifo, priority, or preemptive

if [ $# -lt 2 ]; then
    echo "Usage: $0 <server_type> <port>"
    echo "  server_type: fifo, priority, or preemptive"
    echo "  port: port number to listen on"
    exit 1
fi

SERVER_TYPE=$1
PORT=$2

case $SERVER_TYPE in
    fifo)
        SERVER="./server_fifo"
        ;;
    priority)
        SERVER="./server_priority"
        ;;
    preemptive)
        SERVER="./server_preemptive"
        ;;
    *)
        echo "Error: Invalid server type. Use: fifo, priority, or preemptive"
        exit 1
        ;;
esac

if [ ! -f "$SERVER" ]; then
    echo "Error: Server executable not found: $SERVER"
    echo "Please run 'make' first to build the servers."
    exit 1
fi

echo "Starting $SERVER_TYPE server on port $PORT..."
echo "Press Ctrl+C to stop the server"
echo ""

$SERVER $PORT

