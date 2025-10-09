#!/usr/bin/env bash
# Sample basic system metrics for a given PID
set -euo pipefail
PID="$1"
INTERVAL="$2"
OUTFILE="$3"

echo "timestamp,cpu_percent,rss_kb,vsz_kb,threads,vol_ctxt,nonvol_ctxt" >"$OUTFILE"

while kill -0 "$PID" 2>/dev/null; do
  ts=$(date --iso-8601=ns)
  read rss vsz threads < <(ps -p "$PID" -o rss=,vsz=,nlwp=)
  vol=$(grep voluntary_ctxt_switches /proc/$PID/status | awk '{print $2}')
  nonvol=$(grep nonvoluntary_ctxt_switches /proc/$PID/status | awk '{print $2}')
  cpu=$(ps -p "$PID" -o %cpu=)
  echo "$ts,$cpu,$rss,$vsz,$threads,$vol,$nonvol" >>"$OUTFILE"
  sleep "$INTERVAL"
done
