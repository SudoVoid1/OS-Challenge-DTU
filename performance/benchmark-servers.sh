#!/bin/bash

source ./server-config.sh
MONITOR_DURATION=10  # seconds to monitor

# Check if experiment name is passed
if [ -z "$1" ]; then
    echo "Usage: $0 <server_name>"
    echo "Available servers: ${!servers[@]}"
    exit 1
fi

name="$1"
CMD="${servers[$name]}"

if [ -z "$CMD" ]; then
    echo "Error: Unknown server '$name'"
    exit 1
fi

LOG="metrics_${name}.csv"
SUMMARY="summary_${name}.txt"

echo "Running $name server: $CMD"
echo "Time,PID,CPU (%),Memory (KB),Threads" > "$LOG"

# Start server
eval "$CMD" &
PARENT_PID=$!
echo "Monitoring PID: $PARENT_PID"

for ((i=0; i<$MONITOR_DURATION; i++)); do
    PIDS=$(pgrep -P $PARENT_PID)
    PIDS="$PARENT_PID $PIDS"

    for PID in $PIDS; do
        STATS=$(ps -p $PID -o %cpu=,rss=,nlwp= --no-headers)
        echo "$(date +%s),$PID,$STATS" >> "$LOG"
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
