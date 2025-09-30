#!/bin/bash

# Define server commands with arguments
declare -A servers=(
    ["reference"]="(cd ../common && bash run-reference-server.sh)"
    ["current"]="../server 5003"
    ["experiment"]="../experiments/exp-Threads/server 5003"
)

# Check for server name argument
if [ -z "$1" ]; then
    echo "Usage: bash benchmark_server.sh <server_name>"
    echo "Available servers: ${!servers[@]}"
    exit 1
fi

name="$1"
CMD="${servers[$name]}"

if [ -z "$CMD" ]; then
    echo "Error: Unknown server '$name'"
    echo "Available servers: ${!servers[@]}"
    exit 1
fi

LOG="metrics_${name}.csv"
SUMMARY="summary_${name}.txt"

echo "Running '$name' server: $CMD"
echo "Time,PID,CPU (%),Memory (KB),Threads" > "$LOG"

# Trap Ctrl+C to clean up
trap 'echo "Interrupted. Cleaning up..."; kill $PARENT_PID 2>/dev/null; pkill -P $PARENT_PID 2>/dev/null; exit' INT

# Start server
eval "$CMD" &
PARENT_PID=$!
echo "Monitoring PID: $PARENT_PID"

# Monitor until server exits or is killed
while kill -0 $PARENT_PID 2>/dev/null; do
    PIDS=$(pgrep -P $PARENT_PID)
    PIDS="$PARENT_PID $PIDS"

    for PID in $PIDS; do
        read cpu mem threads <<< "$(ps -p $PID -o %cpu=,rss=,nlwp= --no-headers)"
        timestamp=$(date +%s)
        echo "$timestamp,$PID,$cpu,$mem,$threads" >> "$LOG"
    done

    sleep 1
done

# Cleanup
kill $PARENT_PID 2>/dev/null
pkill -P $PARENT_PID 2>/dev/null

echo "$name server monitoring complete. Data saved to $LOG"

# Generate summary
awk -F',' '
NR > 1 {
    cpu[$2]+=$3; mem[$2]+=$4; threads[$2]+=$5;
    count[$2]++;
    if ($3 > max_cpu[$2]) max_cpu[$2]=$3;
    if ($4 > max_mem[$2]) max_mem[$2]=$4;
    if ($5 > max_threads[$2]) max_threads[$2]=$5;
}
END {
    for (pid in cpu) {
        print "PID:", pid >> "'"$SUMMARY"'";
        print "  Avg CPU (%):", cpu[pid]/count[pid] >> "'"$SUMMARY"'";
        print "  Peak CPU (%):", max_cpu[pid] >> "'"$SUMMARY"'";
        print "  Avg Memory (KB):", mem[pid]/count[pid] >> "'"$SUMMARY"'";
        print "  Peak Memory (KB):", max_mem[pid] >> "'"$SUMMARY"'";
        print "  Avg Threads:", threads[pid]/count[pid] >> "'"$SUMMARY"'";
        print "  Peak Threads:", max_threads[pid] >> "'"$SUMMARY"'";
        print "" >> "'"$SUMMARY"'";
    }
}' "$LOG"

echo "Summary saved to $SUMMARY"
