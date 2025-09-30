CSV_FILES := metrics_*.csv
SUMMARY_FILES := summary_*.txt

.PHONY: clean run

clean:
	echo "Cleaning Up"
	rm -f $(CSV_FILES) $(SUMMARY_FILES)

run:
	bash benchmark-servers.sh $(name)