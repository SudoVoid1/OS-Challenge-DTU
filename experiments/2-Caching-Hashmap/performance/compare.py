import pandas as pd
import matplotlib.pyplot as plt
import argparse
import os

"""
Loads a CSV log file and computes/simplifies metrics:
 - duration_ms: converts nanoseconds to milliseconds
 - weighted_latency: duration * priority
"""
def load_and_process_log(filename):
    df = pd.read_csv(filename)
    df["duration_ms"] = df["duration_ns"] / 1e6
    df["weighted_latency"] = df["duration_ms"] * df["priority"]
    return df

""" 
Compares statistics between two log files
    Prints stats like:
    - Average latency of all requests
    - Weighted latency (duration of request * priority or the request)
    - First-time latency (first occurance of a request)
    - Repeated request latency (duplicate requests made)
"""
def summarize(df, label):
    print(f"\n=== {label} ===")
    avg_latency = df["duration_ms"].mean()
    score = df["weighted_latency"].mean()
    print(f"Average Latency (ms): {avg_latency:.2f}")
    print(f"Score (Weighted Latency): {score:.2f}")

    # Filter out zero-answer requests (assumed to be misses)
    repeats_only = df[df["answer"] != 0]

    # Identify first-time and repeated requests
    first_occurrences = repeats_only.drop_duplicates(subset="answer", keep="first")
    repeat_occurrences = repeats_only[repeats_only.duplicated(subset="answer", keep=False)]

    # Take the avg over all first/repeat occurences
    first_avg = first_occurrences["duration_ms"].mean()
    repeat_avg = repeat_occurrences["duration_ms"].mean()

    print(f"First-Time Request Latency (ms): {first_avg:.2f}")
    print(f"Repeated Request Latency (ms):  {repeat_avg:.2f}")

    return {
        "avg_latency": avg_latency,
        "score": score,
        "first_avg": first_avg,
        "repeat_avg": repeat_avg,
        "df": df
    }

"""
Based on the --save flag, will either display the graphs locally or download 
them to the current dir.
"""
def save_or_show(fig_name, save):
    if save:
        plt.savefig(fig_name)
        print(f"Saved: {fig_name}")
    else:
        plt.show()


"""
Main logic of the script:
    - Parses the args for the --save flag
    - Loads the log files from the /logs/... directory (should be a .log or .csv file )
    - Generates three comparision plots
        - Histogram of Request Durations 
            - Shows how many requests (frequency) took "x" amount of time.
        - Scatter Plot of Request Index vs Duration 
            - Shows how long each request took to complete
        - Bar Chart of the Weighted Latency per Priority level
            - Gives a weighted latency "score" (duration of request * priority or the request) 
            by the priority level of the request (similar to the assignments score generation)
"""
def main():
    parser = argparse.ArgumentParser(description="Compare baseline and cached logs.")
    parser.add_argument("--save", action="store_true", help="Save plots instead of displaying them")
    args = parser.parse_args()

    # Load both logs
    baseline = load_and_process_log("logs/server-baseline-highrep.log")
    cached = load_and_process_log("logs/server-bloom-highrep.log")

    # Summarize both
    baseline_stats = summarize(baseline, "Baseline")
    cached_stats = summarize(cached, "Cached")

    # 1. Histogram of request durations
    plt.figure(figsize=(10, 6))
    plt.hist(baseline["duration_ms"], bins=40, alpha=0.6, label="Baseline", color="red")
    plt.hist(cached["duration_ms"], bins=40, alpha=0.6, label="Cached", color="green")
    plt.title("Histogram of Request Durations (ms)")
    plt.xlabel("Duration (ms)")
    plt.ylabel("Frequency")
    plt.legend()
    plt.grid(True)
    plt.tight_layout()
    save_or_show("histogram-duration.png", args.save)

    # 2. Scatter plot of request index vs duration
    plt.figure(figsize=(10, 6))
    plt.scatter(baseline.index, baseline["duration_ms"], c="red", s=10, label="Baseline")
    plt.scatter(cached.index, cached["duration_ms"], c="green", s=10, label="Cached")
    plt.title("Request Duration Over Time")
    plt.xlabel("Request Index")
    plt.ylabel("Duration (ms)")
    plt.legend()
    plt.grid(True)
    plt.tight_layout()
    save_or_show("scatter-duration.png", args.save)

    # 3. Bar chart of average weighted latency by priority
    plt.figure(figsize=(10, 6))
    baseline.groupby("priority")["weighted_latency"].mean().plot(kind="bar", alpha=0.6, color="red", label="Baseline")
    cached.groupby("priority")["weighted_latency"].mean().plot(kind="bar", alpha=0.6, color="green", label="Cached")
    plt.title("Average Weighted Latency by Priority")
    plt.xlabel("Priority Level")
    plt.ylabel("Weighted Latency (ms)")
    plt.legend()
    plt.tight_layout()
    save_or_show("score-by-priority.png", args.save)


if __name__ == "__main__":
    main()
