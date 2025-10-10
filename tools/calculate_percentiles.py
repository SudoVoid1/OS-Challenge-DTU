#!/usr/bin/env python3
"""
Read a CSV of latencies (us) and compute avg, p50, p95, p99.
Input CSV format (with header):
	latency_usec,priority
Output (stdout):
	avg,p50,p95,p99
Where numbers are integers (microseconds). If no data, prints N/A,N/A,N/A,N/A
"""

import csv
import math
import sys
from typing import List, Tuple


def nearest_rank_percentile(sorted_vals: List[int], p: float) -> int:
    """Compute the nearest-rank percentile for p in [0,100]. Returns int value.
    If list is empty, raises ValueError.
    """
    if not sorted_vals:
        raise ValueError("empty list")
    n = len(sorted_vals)
    # Nearest-rank: rank = ceil(p/100 * n)
    rank = max(1, int(math.ceil(p / 100.0 * n)))
    return sorted_vals[rank - 1]


def compute_stats(latencies: List[int]) -> Tuple[str, str, str, str]:
    if not latencies:
        return ("N/A", "N/A", "N/A", "N/A")
    vals = sorted(latencies)
    avg = int(round(sum(vals) / float(len(vals))))
    p50 = nearest_rank_percentile(vals, 50.0)
    p95 = nearest_rank_percentile(vals, 95.0)
    p99 = nearest_rank_percentile(vals, 99.0)
    return (str(avg), str(p50), str(p95), str(p99))


def read_latencies(csv_path: str) -> List[int]:
    latencies: List[int] = []
    with open(csv_path, newline="") as f:
        reader = csv.DictReader(f)
        # Expect header latency_usec,priority
        for row in reader:
            try:
                lat = int(row.get("latency_usec", "").strip())
            except Exception:
                continue
            latencies.append(lat)
    return latencies


def main() -> int:
    if len(sys.argv) != 2:
        print(f"Usage: {sys.argv[0]} <latencies.csv>")
        return 1
    lat_path = sys.argv[1]
    try:
        lats = read_latencies(lat_path)
        avg, p50, p95, p99 = compute_stats(lats)
        print(f"{avg},{p50},{p95},{p99}")
        return 0
    except FileNotFoundError:
        print("N/A,N/A,N/A,N/A")
        return 0
    except Exception as e:
        # Be forgiving for pipeline use
        print("N/A,N/A,N/A,N/A")
        return 0


if __name__ == "__main__":
    raise SystemExit(main())
