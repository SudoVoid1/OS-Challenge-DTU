#!/usr/bin/env python3
import sys
import re
import pandas as pd
import numpy as np
import matplotlib.pyplot as plt
from pathlib import Path

if len(sys.argv) < 2:
    print("Usage: analyze.py <run-folder>")
    sys.exit(1)

run_dir = Path(sys.argv[1])
client_file = run_dir / "client.out"
sys_file = run_dir / "sysmetrics.csv"

# Parse client output lines like: "[1 123 123 5] 1000"
pat = re.compile(r"\[(\d)\s+(\d+)\s+(\d+)\s+(\d+)\]\s+(\d+)")
rows = []
with open(client_file) as f:
    for line in f:
        m = pat.search(line)
        if m:
            correct, inputnum, answer, p, latency = m.groups()
            rows.append((int(correct), int(inputnum),
                        int(answer), int(p), int(latency)))
client = pd.DataFrame(
    rows, columns=["correct", "input", "answer", "priority", "lat_us"])

print("Total requests:", len(client))
print("Reliability:", client['correct'].mean())
for p in [50, 90, 99]:
    print(f"Latency p{p}: {np.percentile(client['lat_us'], p):.1f} µs")

# Plot latency CDF
vals = np.sort(client['lat_us'])
cdf = np.arange(len(vals))/len(vals)
plt.figure()
plt.plot(vals, cdf)
plt.xlabel("Latency (µs)")
plt.ylabel("CDF")
plt.title(run_dir.name)
plt.grid(True)
plt.savefig(run_dir/"latency_cdf.png")

# Plot CPU over time (if sampled)
if sys_file.exists():
    sysm = pd.read_csv(sys_file)
    plt.figure()
    plt.plot(sysm["cpu_percent"], label="CPU %")
    plt.xlabel("Sample #")
    plt.ylabel("CPU %")
    plt.title("Server CPU usage")
    plt.grid(True)
    plt.savefig(run_dir/"cpu_usage.png")
print("Plots saved in:", run_dir)
