#!/usr/bin/env python3
"""
Parse and compare results from Experiment 5 priority scheduling tests.

This script parses client output logs and generates comparison tables.
"""

import re
import os
import sys
from pathlib import Path
from collections import defaultdict

def parse_client_log(log_file):
    """Parse a client output log file and extract metrics."""
    if not os.path.exists(log_file):
        return None
    
    metrics = {}
    
    try:
        with open(log_file, 'r') as f:
            content = f.read()
            
        # Try to extract score (weighted latency)
        score_match = re.search(r'score[:\s]+([0-9]+\.[0-9]+)', content, re.IGNORECASE)
        if score_match:
            metrics['score'] = float(score_match.group(1))
        
        # Try to extract reliability
        reliability_match = re.search(r'reliability[:\s]+([0-9]+\.?[0-9]*)%?', content, re.IGNORECASE)
        if reliability_match:
            metrics['reliability'] = float(reliability_match.group(1))
        
        # Try to extract average latency
        latency_match = re.search(r'(?:average|mean).*?latency[:\s]+([0-9]+\.[0-9]+)', content, re.IGNORECASE)
        if latency_match:
            metrics['avg_latency_ms'] = float(latency_match.group(1))
        
        # Try to extract total time
        time_match = re.search(r'total.*?time[:\s]+([0-9]+\.[0-9]+)', content, re.IGNORECASE)
        if time_match:
            metrics['total_time_s'] = float(time_match.group(1))
        
        # Try to extract throughput
        throughput_match = re.search(r'throughput[:\s]+([0-9]+\.[0-9]+)', content, re.IGNORECASE)
        if throughput_match:
            metrics['throughput'] = float(throughput_match.group(1))
        
    except Exception as e:
        print(f"Error parsing {log_file}: {e}", file=sys.stderr)
        return None
    
    return metrics

def main():
    if len(sys.argv) < 2:
        print("Usage: python3 parse_results.py <log_directory>")
        print("  Example: python3 parse_results.py results/logs")
        sys.exit(1)
    
    log_dir = Path(sys.argv[1])
    if not log_dir.exists():
        print(f"Error: Directory not found: {log_dir}")
        sys.exit(1)
    
    # Find all log files
    log_files = list(log_dir.glob("*.log"))
    if not log_files:
        print(f"No log files found in {log_dir}")
        sys.exit(1)
    
    # Parse all logs
    results = defaultdict(dict)
    
    for log_file in log_files:
        # Parse filename: server_type_testname.log
        match = re.match(r'(\w+)_(\w+)\.log$', log_file.name)
        if not match:
            continue
        
        server_type = match.group(1)
        test_name = match.group(2)
        
        metrics = parse_client_log(log_file)
        if metrics:
            results[test_name][server_type] = metrics
    
    # Print comparison table
    print("=" * 80)
    print("Experiment 5: Priority Scheduling - Results Comparison")
    print("=" * 80)
    print()
    
    for test_name in sorted(results.keys()):
        print(f"Test Scenario: {test_name.upper()}")
        print("-" * 80)
        
        # Get all server types for this test
        server_types = sorted(results[test_name].keys())
        
        # Print header
        print(f"{'Metric':<20}", end="")
        for server in server_types:
            print(f"{server:>15}", end="")
        print()
        print("-" * 80)
        
        # Print each metric
        metrics_to_show = ['score', 'reliability', 'avg_latency_ms', 'total_time_s', 'throughput']
        
        for metric in metrics_to_show:
            values = []
            for server in server_types:
                value = results[test_name][server].get(metric)
                if value is not None:
                    if metric == 'reliability':
                        values.append(f"{value:.1f}%")
                    elif metric in ['score', 'avg_latency_ms']:
                        values.append(f"{value:.2f}")
                    elif metric == 'total_time_s':
                        values.append(f"{value:.2f}s")
                    else:
                        values.append(f"{value:.2f}")
                else:
                    values.append("N/A")
            
            if any(v != "N/A" for v in values):
                metric_display = metric.replace('_', ' ').title()
                print(f"{metric_display:<20}", end="")
                for val in values:
                    print(f"{val:>15}", end="")
                print()
        
        print()
    
    # Calculate improvements
    print("=" * 80)
    print("Improvement Analysis")
    print("=" * 80)
    print()
    
    for test_name in sorted(results.keys()):
        if 'fifo' not in results[test_name] or 'score' not in results[test_name]['fifo']:
            continue
        
        fifo_score = results[test_name]['fifo']['score']
        print(f"{test_name.upper()} scenario (baseline FIFO score: {fifo_score:.2f}):")
        
        for server in ['priority', 'preemptive']:
            if server in results[test_name] and 'score' in results[test_name][server]:
                server_score = results[test_name][server]['score']
                improvement = ((fifo_score - server_score) / fifo_score) * 100
                print(f"  {server:12s}: {server_score:.2f} ({improvement:+.1f}% improvement)")
        print()

if __name__ == '__main__':
    main()

