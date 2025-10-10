#!/usr/bin/env python3
"""
Parse client output and extract latency measurements
"""

import sys
import re

def parse_client_output(input_file, output_file):
    """
    Parse client output format:
    [correct start_answer server_answer priority] latency_usec
    """
    latencies = []
    priorities = []
    correct_count = 0
    total_count = 0
    
    with open(input_file, 'r') as f:
        for line in f:
            # Match the output format: [1 123456 123456 5] 12345
            match = re.match(r'\[(\d+)\s+(\d+)\s+(\d+)\s+(\d+)\]\s+(\d+)', line.strip())
            if match:
                is_correct = int(match.group(1))
                priority = int(match.group(4))
                latency = int(match.group(5))
                
                latencies.append(latency)
                priorities.append(priority)
                correct_count += is_correct
                total_count += 1
    
    # Write to CSV
    with open(output_file, 'w') as f:
        f.write("latency_usec,priority\n")
        for lat, pri in zip(latencies, priorities):
            f.write(f"{lat},{pri}\n")
    
    print(f"Parsed {total_count} requests, {correct_count} correct ({100*correct_count/max(total_count,1):.1f}%)")
    return latencies, priorities

if __name__ == "__main__":
    if len(sys.argv) != 3:
        print(f"Usage: {sys.argv[0]} <client_output.txt> <output.csv>")
        sys.exit(1)
    
    parse_client_output(sys.argv[1], sys.argv[2])