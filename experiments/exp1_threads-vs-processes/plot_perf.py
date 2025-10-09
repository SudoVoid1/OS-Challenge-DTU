#!/usr/bin/env python3
"""
Simple perf plotting for exp1.

Usage:
  python3 plot_perf.py results/*.csv

Produces:
  - results/latency_timeseries.png
  - results/latency_boxplot.png

Requires: pandas, matplotlib
  pip3 install pandas matplotlib
"""
import sys
import os
import pandas as pd
import matplotlib.pyplot as plt


def load_files(paths):
    dfs = []
    for p in paths:
        if not os.path.exists(p):
            print(f"Skipping missing {p}")
            continue
        df = pd.read_csv(p)
        # derive mode tag from filename
        tag = os.path.splitext(os.path.basename(p))[0]
        df['run'] = tag
        dfs.append(df)
    if not dfs:
        raise SystemExit('No files loaded')
    return pd.concat(dfs, ignore_index=True)


def main(paths):
    df = load_files(paths)
    # convert ns to ms
    df['lat_ms'] = df['duration_ns'] / 1e6

    outdir = os.path.dirname(paths[0]) if paths else '.'

    # Time series: plot latency over start_ns grouped by run
    plt.figure(figsize=(10, 6))
    for run, g in df.groupby('run'):
        plt.plot((g['start_ns'] - g['start_ns'].min())/1e9,
                 g['lat_ms'], marker='o', linestyle='-', label=run)
    plt.xlabel('seconds since run start')
    plt.ylabel('latency (ms)')
    plt.legend()
    plt.title('Request latency over time')
    plt.tight_layout()
    plt.savefig(os.path.join(outdir, 'latency_timeseries.png'))

    # Boxplot by mode column (mode field inside CSV)
    plt.figure(figsize=(8, 6))
    # ensure mode is categorical
    df.boxplot(column='lat_ms', by='mode')
    plt.title('Latency by mode')
    plt.suptitle('')
    plt.ylabel('latency (ms)')
    plt.tight_layout()
    plt.savefig(os.path.join(outdir, 'latency_boxplot.png'))

    print('Plots written to', outdir)


if __name__ == '__main__':
    if len(sys.argv) < 2:
        print('Usage: plot_perf.py results/*.csv')
        raise SystemExit(1)
    main(sys.argv[1:])
