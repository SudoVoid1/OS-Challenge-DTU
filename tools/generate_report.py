#!/usr/bin/env python3
"""
Generate a simple report for a benchmarking session directory.

Input: path to a session dir containing summary.csv (from benchmark.sh)
Output: prints a short text summary and writes an aggregate CSV alongside.
"""

import csv
import os
import sys
from typing import Dict, List


def read_summary(path: str) -> List[Dict[str, str]]:
    rows: List[Dict[str, str]] = []
    with open(path, newline="") as f:
        rows = list(csv.DictReader(f))
    return rows


def to_float(s: str) -> float:
    try:
        return float(s)
    except Exception:
        return float("nan")


def aggregate(rows: List[Dict[str, str]]) -> Dict[str, float]:
    if not rows:
        return {}
    rel = [to_float(r.get("reliability", "nan")) for r in rows]
    score = [to_float(r.get("score", "nan")) for r in rows]
    avg = [to_float(r.get("avg_latency", "nan")) for r in rows]
    p50 = [to_float(r.get("p50_latency", "nan")) for r in rows]
    p95 = [to_float(r.get("p95_latency", "nan")) for r in rows]
    p99 = [to_float(r.get("p99_latency", "nan")) for r in rows]

    # Filter NaNs for averages
    def clean(vals: List[float]) -> List[float]:
        return [v for v in vals if v == v]

    c = {
        "runs": len(rows),
        "reliability_mean": sum(clean(rel)) / len(clean(rel)) if clean(rel) else float("nan"),
        "score_mean": sum(clean(score)) / len(clean(score)) if clean(score) else float("nan"),
        "avg_latency_mean": sum(clean(avg)) / len(clean(avg)) if clean(avg) else float("nan"),
        "p50_latency_mean": sum(clean(p50)) / len(clean(p50)) if clean(p50) else float("nan"),
        "p95_latency_mean": sum(clean(p95)) / len(clean(p95)) if clean(p95) else float("nan"),
        "p99_latency_mean": sum(clean(p99)) / len(clean(p99)) if clean(p99) else float("nan"),
    }
    return c


def write_aggregate_csv(agg: Dict[str, float], out_path: str) -> None:
    fields = list(agg.keys())
    with open(out_path, "w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=fields)
        w.writeheader()
        w.writerow(agg)


def main() -> int:
    if len(sys.argv) != 1 + 1:
        print(f"Usage: {sys.argv[0]} <session_dir>")
        return 1
    session_dir = sys.argv[1]
    summary_csv = os.path.join(session_dir, "summary.csv")
    if not os.path.exists(summary_csv):
        print(f"summary.csv not found in {session_dir}")
        return 0

    rows = read_summary(summary_csv)
    agg = aggregate(rows)

    print("=== Session Report ===")
    print(f"Session: {os.path.abspath(session_dir)}")
    print(f"Runs: {agg.get('runs', 0)}")
    print(
        f"Reliability mean: {agg.get('reliability_mean', float('nan')):.2f}%")
    print(f"Score mean: {agg.get('score_mean', float('nan')):.2f}")
    print(
        f"Avg latency mean (us): {agg.get('avg_latency_mean', float('nan')):.0f}")
    print(
        f"P50 latency mean (us): {agg.get('p50_latency_mean', float('nan')):.0f}")
    print(
        f"P95 latency mean (us): {agg.get('p95_latency_mean', float('nan')):.0f}")
    print(
        f"P99 latency mean (us): {agg.get('p99_latency_mean', float('nan')):.0f}")

    # Save aggregate CSV
    out_csv = os.path.join(session_dir, "aggregate.csv")
    write_aggregate_csv(agg, out_csv)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
