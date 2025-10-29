#!/usr/bin/env python3

"""
Runs multiple instances of the './run-client.sh' script in parallel
to load-test the servers.

This script is designed to fix the "serial client" problem identified
during analysis, where the server's throughput was limited by the
client sending one request at a time.

Usage:
Navigate to the benchmark-clients/ folder and run:

    python3 ../experiments/3-Interrequest-Parallelism/performance/run_parallel_test.py <concurrency> <port>
    
Example:

    # Run 200 clients at the same time against port 5003
    python3 ../experiments/3-Interrequest-Parallelism/performance/run_parallel_test.py 200 5003
"""

import subprocess
import sys
import time


def main():
    if len(sys.argv) != 3:
        sys.exit(1)

    try:
        concurrency = int(sys.argv[1])
        port = sys.argv[2]  # Keep port as a string
    except ValueError:
        print("Error: <concurrency> must be an integer.")
        sys.exit(1)

    # Assumes run-client.sh is in the current directory or on the PATH
    client_script = './run-client-milestone-copy.sh'
    command = [client_script, port]

    print(f"Starting {concurrency} parallel clients against port {port}...")

    start_time = time.time()
    processes = []

    try:
        # --- Launch all processes in parallel ---
        for i in range(concurrency):
            # subprocess.Popen starts the command and immediately moves on
            p = subprocess.Popen(
                command, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            processes.append(p)
            print(f"  > Started client {i+1}/{concurrency} (PID: {p.pid})")

    except FileNotFoundError:
        print(f"--- ERROR: Client script not found at: {client_script}")
        print("Make sure you are in the correct directory and it is executable.")
        sys.exit(1)
    except Exception as e:
        print(f"--- ERROR starting processes: {e}")
        sys.exit(1)

    print(f"\nWaiting for all {len(processes)} clients to finish...")

    # --- Wait for all of them to complete ---
    for i, p in enumerate(processes):
        p.wait()
        print(f"  > Client {i+1} finished.")

    end_time = time.time()

    print("\n" + "="*40)
    print("Parallel Test Complete")
    print(f"Total clients run: {concurrency}")
    print(f"Total time: {end_time - start_time:.2f} seconds")
    print("="*40)
    print("\nNow, run the analysis script on your new logs:")
    print("  python3 performance/compare.py")


if __name__ == "__main__":
    main()
