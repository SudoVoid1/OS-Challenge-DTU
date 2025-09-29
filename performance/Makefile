# Makefile for benchmarking and cleanup

# File patterns to clean
CSV_FILES := metrics_*.csv
SUMMARY_FILES := summary_*.txt

.PHONY: clean run

# Clean up all benchmark output
clean:
    @echo "Cleaning up benchmark output files..."
    @rm -f $(CSV_FILES) $(SUMMARY_FILES)
    @echo "Done. Removed all *.csv and summary_*.txt files."

# Run benchmark for a given server name
# Usage: make run name=experiment
run:
    @echo "Running benchmark for '$(name)'..."
    @bash benchmark_server.sh $(name)
