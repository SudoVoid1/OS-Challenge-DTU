import pandas as pd
import matplotlib.pyplot as plt
import glob
import argparse

# Parse command-line arguments
parser = argparse.ArgumentParser(description="Visualize benchmark metrics.")
parser.add_argument("--save", action="store_true", help="Save plots as PNG instead of displaying them")
args = parser.parse_args()

files = glob.glob("metrics_*.csv")
metrics = ["CPU (%)", "Memory (KB)", "Threads"]

fig, axes = plt.subplots(2, 2, figsize=(14, 8), sharex=True)
axes = axes.flatten()

for i, metric in enumerate(metrics):
    ax = axes[i]

    for file in files:
        name = file.split("_")[1].split(".")[0]
        df = pd.read_csv(file)
        df["Time"] = df["Time"] - df["Time"].min()

        agg_method = "sum" if metric == "CPU (%)" else "mean"
        df_grouped = df.groupby("Time").agg({metric: agg_method}).reset_index()

        ax.plot(df_grouped["Time"], df_grouped[metric], label=name)
        ax.scatter(df_grouped["Time"], df_grouped[metric], s=20)

    ax.set_title(f"{metric} Over Time")
    ax.set_ylabel(metric)
    ax.grid(True)
    ax.legend()

axes[-1].set_xlabel("Seconds Since Start")
plt.tight_layout()
if args.save:
    plt.savefig("benchmark_metrics.png")
else:
    plt.show()

