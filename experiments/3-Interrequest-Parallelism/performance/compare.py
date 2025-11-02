"""
Performance Log Comparison Script

This script reads log files from the baseline, multiprocessing (MP),
and thread pool (Pool) servers, performs a detailed numerical analysis,
and generates graphs to compare their performance.
"""

import pandas as pd
import seaborn as sns
import matplotlib.pyplot as plt
import numpy as np
import sys
from pathlib import Path

# --- Configuration ---

# Get the directory of the current script (e.g., /performance)
BASE_DIR = Path(__file__).parent.resolve()
LOG_DIR = BASE_DIR / 'logs'
OUTPUT_DIR = BASE_DIR / 'graphs'

# Define the log files to analyze
LOG_FILES_TO_COMPARE = {
    'baseline': LOG_DIR / 'server_baseline.log',
    'multiprocessing': LOG_DIR / 'server_mp.log',
    'thread_pool': LOG_DIR / 'server_pool.log',
}

# --- Helper Functions ---


def load_all_data(log_files_dict):
    """
    Loads all specified log files into a single, combined pandas DataFrame.

    Args:
        log_files_dict (dict): A dictionary mapping model names to file paths.

    Returns:
        pd.DataFrame: A combined DataFrame with all data, or None if errors.
    """
    all_data = []
    print(f"Loading data from {LOG_DIR}...")

    for model_name, file_path in log_files_dict.items():
        if not file_path.exists():
            print(
                f"--- WARNING: Log file not found, skipping: {file_path}", file=sys.stderr)
            continue

        try:
            # Load the CSV data.
            # Use on_bad_lines='skip' to automatically filter out
            # any repeated/corrupted header lines.
            df = pd.read_csv(file_path, on_bad_lines='skip')

            # Drop rows with non-numeric data that may have been skipped
            df = df.dropna()

            # Add a 'model' column to identify this dataset
            df['model'] = model_name

            # Standardize the worker_id column (it's 'pid' for mp, 'tid' for pool)
            df.rename(columns={df.columns[0]: 'worker_id'}, inplace=True)

            # --- Add useful calculated columns ---
            # Convert nanoseconds to milliseconds and seconds for easier reading
            df['duration_ms'] = df['duration_ns'] / 1_000_000
            df['duration_s'] = df['duration_ns'] / 1_000_000_000

            # Normalize start/end times to be "seconds since test start"
            min_start_ns = df['start_ns'].min()
            df['start_time_s'] = (
                df['start_ns'] - min_start_ns) / 1_000_000_000
            df['end_time_s'] = (df['end_ns'] - min_start_ns) / 1_000_000_000

            # Log-transform duration for better histogram plotting
            # Add a small epsilon to avoid log(0) if any durations are 0
            df['log_duration_ms'] = np.log10(df['duration_ms'] + 1e-6)

            all_data.append(df)
            print(f"  > Loaded {len(df)} requests for '{model_name}'")

        except Exception as e:
            print(
                f"--- ERROR: Failed to load or process {file_path}: {e}", file=sys.stderr)

    if not all_data:
        print("--- ERROR: No valid log data was loaded. Exiting.", file=sys.stderr)
        return None

    # Combine all individual dataframes into one master dataframe
    return pd.concat(all_data).reset_index(drop=True)


def run_numerical_analysis(df):
    """
    Prints a detailed numerical summary (throughput, latency) for each model.
    """
    print("\n" + "="*80)
    print("                      NUMERICAL ANALYSIS")
    print("="*80)

    # Calculate total execution time for each model
    def calculate_total_time(group):
        return group['end_time_s'].max() - group['start_time_s'].min()

    total_time = df.groupby('model', group_keys=False).apply(
        calculate_total_time, include_groups=False)

    # Calculate latency statistics
    # Use 'duration_ms' for human-readable latency stats
    latency_summary = df.groupby('model')['duration_ms'].describe(
        percentiles=[.5, .90, .95, .99]
    ).copy()
    latency_summary.rename(columns={'50%': 'median_ms'}, inplace=True)

    # Calculate throughput (Requests per Second)
    # We group by model, then find the *total time* for each test run
    # (max end time - min start time) and divide by total requests.
    def calculate_throughput(group):
        total_time_s = (group['end_time_s'].max() -
                        group['start_time_s'].min())
        total_requests = len(group)
        if total_time_s == 0:
            return np.inf
        return total_requests / total_time_s

    # Note: Use include_groups=False to silence the FutureWarning
    throughput = df.groupby('model', group_keys=False).apply(
        calculate_throughput, include_groups=False)

    # Calculate total number of requests
    request_count = df.groupby('model').size()

    # Combine stats into one summary table
    summary_table = latency_summary
    summary_table['total_time_s'] = total_time
    summary_table['total_requests'] = request_count
    summary_table['throughput_rps'] = throughput

    # Reorder columns for better readability
    column_order = ['count', 'total_time_s', 'total_requests', 'throughput_rps',
                    'mean', 'median_ms', '90%', '95%', '99%', 'std', 'min', 'max']
    summary_table = summary_table[[
        col for col in column_order if col in summary_table.columns]]

    print("\n--- Overall Performance Metrics ---")
    print(summary_table.to_markdown(floatfmt=".2f"))

    # Print speedup analysis
    print("\n--- Speedup Analysis (vs Baseline) ---")
    if 'baseline' in total_time.index:
        baseline_time = total_time['baseline']
        for model in total_time.index:
            if model != 'baseline':
                speedup = baseline_time / total_time[model]
                print(
                    f"  {model:20s}: {speedup:.2f}x speedup ({total_time[model]:.2f}s vs {baseline_time:.2f}s)")
    else:
        print("  (baseline not found, skipping speedup analysis)")

    print("\n")


def plot_timeline_gantt(data, color, **kwargs):
    """
    A helper function for FacetGrid to plot a concurrency timeline.
    This creates a Gantt-like chart of worker activity.
    """
    ax = plt.gca()

    # Map high-cardinality worker IDs (like PIDs) to simple Y-axis ticks
    worker_ids = sorted(data['worker_id'].unique())
    y_ticks = list(range(len(worker_ids)))
    id_to_y = {wid: i for i, wid in enumerate(worker_ids)}

    data_copy = data.copy()  # Avoid SettingWithCopyWarning

    # Handle potential empty data
    if data_copy.empty:
        return

    data_copy['y'] = data_copy['worker_id'].map(id_to_y)

    # Plot the horizontal bars
    ax.barh(
        y=data_copy['y'],
        left=data_copy['start_time_s']*1000,  # Convert to milliseconds
        width=data_copy['duration_s']*1000,  # Convert to milliseconds
        height=0.8,
        alpha=0.75,
        color=color
    )

    # Set Y-axis labels
    # If we have too many workers (e.g., > 50 for multiprocessing),
    # don't render all labels, just show the count.
    if len(worker_ids) > 50:
        ax.set_yticks([])
        ax.set_ylabel(f"{len(worker_ids)} Workers")
    elif len(worker_ids) > 0:
        ax.set_yticks(y_ticks)
        ax.set_yticklabels(worker_ids)
        ax.set_ylabel("Worker ID (PID/TID)")
    else:
        ax.set_yticks([])
        ax.set_ylabel("No Workers")


def plot_active_workers(df, output_path):
    """
    Generates a line plot of active workers (PIDs/TIDs) over time.
    """
    print("  > Generating 5_active_workers_over_time.png...")
    plt.figure(figsize=(15, 8))

    # Find the global time range
    min_start_s = df['start_time_s'].min()
    max_end_s = df['end_time_s'].max()

    # Create 200 time bins across the experiment duration
    time_bins = np.linspace(min_start_s, max_end_s, 200)

    plot_data = []

    for model in df['model'].unique():
        model_df = df[df['model'] == model].copy()

        # Calculate active workers for each time bin
        for t in time_bins:
            # Find requests that were active *at* time t
            active_requests = model_df[
                (model_df['start_time_s'] <= t) & (model_df['end_time_s'] > t)
            ]
            # Count the number of unique workers for those requests
            active_worker_count = active_requests['worker_id'].nunique()

            plot_data.append({
                'time_s': t,
                'model': model,
                'active_workers': active_worker_count
            })

    # Create the plot DataFrame
    plot_df = pd.DataFrame(plot_data)

    # Draw the line plot
    sns.lineplot(
        data=plot_df,
        x='time_s',
        y='active_workers',
        hue='model',
        style='model',
        lw=2.5
    )

    plt.title('Active Workers (PIDs/TIDs) Over Time', fontsize=16)
    plt.xlabel('Time Since Test Start (seconds)', fontsize=12)
    plt.ylabel('Number of Active Workers', fontsize=12)
    plt.legend(title='Server Model')
    plt.tight_layout()
    plt.savefig(output_path)
    plt.close()
    print("  > Saved 5_active_workers_over_time.png")


def plot_total_execution_time(df, output_path):
    """
    Generates a bar chart comparing total execution time across models.
    """
    print("  > Generating 6_total_execution_time.png...")

    # Calculate total time for each model
    def calculate_total_time(group):
        return group['end_time_s'].max() - group['start_time_s'].min()

    total_time = df.groupby('model', group_keys=False).apply(
        calculate_total_time, include_groups=False)

    # Create DataFrame for plotting
    plot_df = pd.DataFrame({
        'model': total_time.index,
        'total_time_s': total_time.values
    })

    # Sort by time (fastest first)
    plot_df = plot_df.sort_values('total_time_s')

    # Create bar chart
    plt.figure(figsize=(10, 6))
    bars = plt.bar(plot_df['model'], plot_df['total_time_s'],
                   color=['#2ecc71', '#3498db', '#e74c3c'])

    # Add value labels on top of bars
    for bar in bars:
        height = bar.get_height()
        plt.text(bar.get_x() + bar.get_width()/2., height,
                 f'{height:.2f}s',
                 ha='center', va='bottom', fontsize=12, fontweight='bold')

    # Add speedup annotations if baseline exists
    if 'baseline' in plot_df['model'].values:
        baseline_time = plot_df[plot_df['model'] ==
                                'baseline']['total_time_s'].values[0]
        for idx, row in plot_df.iterrows():
            if row['model'] != 'baseline':
                speedup = baseline_time / row['total_time_s']
                plt.text(row['model'], row['total_time_s'] / 2,
                         f'{speedup:.2f}x\nfaster',
                         ha='center', va='center',
                         fontsize=11, fontweight='bold',
                         color='white',
                         bbox=dict(boxstyle='round', facecolor='black', alpha=0.7))

    plt.title('Total Execution Time Comparison',
              fontsize=16, fontweight='bold')
    plt.xlabel('Server Model', fontsize=12)
    plt.ylabel('Total Time (seconds)', fontsize=12)
    plt.grid(axis='y', alpha=0.3)
    plt.tight_layout()
    plt.savefig(output_path)
    plt.close()
    print("  > Saved 6_total_execution_time.png")


def create_graphs(df, output_dir):
    """
    Generates and saves all performance graphs.
    """
    print(f"Generating graphs in {output_dir}...")

    # Set the plotting style
    sns.set_theme(style="whitegrid", palette="colorblind")

    # --- 1. Request Duration Distribution (Boxplot) ---
    plt.figure(figsize=(12, 7))
    sns.boxplot(x='model', y='duration_ms', data=df)
    plt.title('Request Duration Distribution by Server Model', fontsize=16)
    plt.ylabel('Request Duration (ms) - Log Scale', fontsize=12)
    plt.xlabel('Server Model', fontsize=12)
    plt.yscale('log')  # Latency is almost always best viewed on a log scale
    plt.tight_layout()
    plt.savefig(output_dir / '1_duration_distribution_boxplot.png')
    plt.close()
    print("  > Saved 1_duration_distribution_boxplot.png")

    # --- 2. Request Duration Histogram (Overlayed) ---
    plt.figure(figsize=(12, 7))
    # Plot as a step-filled histogram
    sns.histplot(
        data=df,
        x='log_duration_ms',
        hue='model',
        element='step',  # Use 'step' for a clean overlay
        kde=True,       # Add a Kernel Density Estimate line
        bins=50
    )
    plt.title('Request Duration Histograms (Overlayed)', fontsize=16)
    plt.xlabel('log10(Request Duration in ms)', fontsize=12)
    plt.ylabel('Count', fontsize=12)
    plt.tight_layout()
    plt.savefig(output_dir / '2_duration_histograms_overlay.png')
    plt.close()
    print("  > Saved 2_duration_histograms_overlay.png")

    # --- 3. Latency Over Time (Scatter Plot - Overlayed) ---
    plt.figure(figsize=(15, 8))
    sns.scatterplot(
        data=df,
        x='start_time_s',
        y='duration_ms',
        hue='model',
        alpha=0.5,  # Use transparency to see dense clusters
        s=20       # Use small markers
    )
    plt.title('Request Latency Over Time', fontsize=16)
    plt.xlabel('Time Since Test Start (seconds)', fontsize=12)
    plt.ylabel('Request Duration (ms) - Log Scale', fontsize=12)
    plt.yscale('log')
    plt.legend(title='Server Model')
    plt.tight_layout()
    plt.savefig(output_dir / '3_latency_over_time.png')
    plt.close()
    print("  > Saved 3_latency_over_time.png")

    # --- 4. Concurrency Timeline (Gantt Chart - Faceted) ---
    # This plot *must* be faceted, as overlaying makes no sense.
    # It's the best way to prove parallelism.
    g = sns.FacetGrid(
        df,
        row='model',
        hue='model',
        height=3,
        aspect=4,  # Make it wide
        sharex=True,
        sharey=False  # Workers are not shared
    )
    g.map_dataframe(plot_timeline_gantt)
    g.set_titles(row_template="{row_name} Model")
    g.set_axis_labels('Time Since Test Start (milliseconds)', 'Worker')
    g.fig.suptitle('Server Concurrency Timeline (Gantt-style)',
                   fontsize=16, y=1.03)
    plt.tight_layout()
    plt.savefig(output_dir / '4_concurrency_timeline.png')
    plt.close()
    print("  > Saved 4_concurrency_timeline.png")

    # --- 5. NEW: Active Workers Over Time ---
    plot_active_workers(df, output_dir / '5_active_workers_over_time.png')

    # --- 6. NEW: Total Execution Time Bar Chart ---
    plot_total_execution_time(df, output_dir / '6_total_execution_time.png')


def main():
    """
    Main execution function.
    """
    # Ensure the output directory exists
    OUTPUT_DIR.mkdir(parents=True, exist_ok=True)

    # 1. Load and process all data
    combined_df = load_all_data(LOG_FILES_TO_COMPARE)

    if combined_df is None:
        sys.exit(1)

    # 2. Run and print numerical analysis
    run_numerical_analysis(combined_df)

    # 3. Generate and save graphs
    create_graphs(combined_df, OUTPUT_DIR)

    print("\n" + "="*80)
    print("Analysis complete. Graphs saved to performance/graphs/")
    print("="*80)


if __name__ == "__main__":
    # Check for dependencies
    try:
        import pandas
        import seaborn
        import matplotlib
    except ImportError as e:
        print(
            f"--- ERROR: Missing required Python package: {e.name}", file=sys.stderr)
        print("Please install the required packages:", file=sys.stderr)
        print("  pip install pandas seaborn matplotlib", file=sys.stderr)
        sys.exit(1)

    main()
