#!/usr/bin/env bash
# Run one or more baseline experiments reproducibly
set -euo pipefail

if [[ $# -lt 2 ]]; then
  echo "Usage: $0 <config.json> <output-dir>"
  exit 1
fi

CFG="$1"
OUTROOT="$2"

server_cmd=$(jq -r .server_cmd "$CFG")
client_cmd=$(jq -r .client_cmd "$CFG")
runs=$(jq -r .runs "$CFG")
warmup=$(jq -r .warmup_s "$CFG")
interval=$(jq -r .sample_interval_s "$CFG")

mkdir -p "$OUTROOT"

for r in $(seq 1 "$runs"); do
  runid="$(date +%Y%m%d-%H%M%S)-run$r"
  RUNDIR="$OUTROOT/$runid"
  mkdir -p "$RUNDIR"

  echo "[INFO] === Starting run $runid ==="
  echo "Config: $CFG" > "$RUNDIR/metadata.json"
  echo "Git hash: $(git rev-parse HEAD)" >> "$RUNDIR/metadata.json"
  echo "System: $(uname -a)" >> "$RUNDIR/metadata.json"

  # Start server
  eval "$server_cmd" >"$RUNDIR/server.stdout" 2>"$RUNDIR/server.stderr" &
  SERVER_PID=$!
  echo $SERVER_PID >"$RUNDIR/server.pid"
  sleep "$warmup"

  # Start system metrics sampler
  ./tools/sample_system_metrics.sh "$SERVER_PID" "$interval" "$RUNDIR/sysmetrics.csv" &
  SAMPLE_PID=$!

  # Run client
  echo "[INFO] Running client..."
  eval "$client_cmd" >"$RUNDIR/client.out" 2>&1 || true

  # Stop background tasks
  kill "$SAMPLE_PID" 2>/dev/null || true
  wait "$SAMPLE_PID" 2>/dev/null || true
  kill "$SERVER_PID" 2>/dev/null || true
  wait "$SERVER_PID" 2>/dev/null || true

  echo "[INFO] Completed run $runid"
done
