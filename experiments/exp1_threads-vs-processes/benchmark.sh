#!/usr/bin/env bash
# Simple benchmark runner for exp1: threads vs processes vs pool

set -euo pipefail

ROOT=$(cd "$(dirname "$0")" && pwd)
PROJECT_ROOT=$(cd "$ROOT/.." && pwd)

SERVER_BIN="$PROJECT_ROOT/../server"
CLIENT_BIN="$PROJECT_ROOT/../../common/$(./../../common/get-bin-path.sh)/client"

OUTDIR="$ROOT/results"
mkdir -p "$OUTDIR"

MODE_LIST=("threads" "processes" "pool:4" "pool:8")

# Client configuration (adjust as needed)
SERVER_ADDR=127.0.0.1
PORT=5003
SEED=3435245
TOTAL=50
START=0
DIFFICULTY=30000000
REP_PROB_PERCENT=20
DELAY_US=600000
PRIO_LAMBDA=1.5

run_once() {
  mode=$1
  tag=$2

  echo "Running mode=$mode tag=$tag"

  # clean perf log
  PERF_CSV="$ROOT/perf.csv"
  rm -f "$PERF_CSV"

  # start server
  $SERVER_BIN $PORT $mode > "$OUTDIR/server_$tag.log" 2>&1 &
  srv_pid=$!
  sleep 1

  # run client generator (blocking)
  $CLIENT_BIN $SERVER_ADDR $PORT $SEED $TOTAL $START $DIFFICULTY $REP_PROB_PERCENT $DELAY_US $PRIO_LAMBDA

  # wait a bit for server to finish sending logs
  sleep 1

  # stop server
  kill -INT $srv_pid || true
  wait $srv_pid 2>/dev/null || true

  # collect perf
  if [ -f "$ROOT/perf.csv" ]; then
    mv "$ROOT/perf.csv" "$OUTDIR/perf_$tag.csv"
  fi
}

i=0
for m in "${MODE_LIST[@]}"; do
  tag="run_${i}"
  run_once "$m" "$tag"
  i=$((i+1))
done

echo "Benchmark runs complete. Results in $OUTDIR"
