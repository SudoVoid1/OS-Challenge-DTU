# Caching Experiment

## 1. Question

If we implement caching, can we reduce latency (and in turn the score) when the client sends requests that have already been processed.

## 2. Hypothesis

Caching repeated request results will reduce average latency and improve score. The benefits will be more pronounced at higher repetition rates and negligable at lower repetition rates.

## 3. Experiment Design

Three implementations were compared:

- **Reference Server**: TODO
- **Baseline (our current implementation)**: All requests are brute-forced.
- **Cached (No Bloom)**: Caches results using a linear-probing hash table.
- **Cached (With Bloom)**: Usings a linear-probing hash table, but adds a Bloom filter to more efficiently identify unseen hashes (ie. ends search early).

Each implementation was tested under three repetition scenarios:

- **No Repetition (0%)**: No matching requests
- **Low Repetition (20%)**: Acouple matching requests have been sent to the server.
- **High Repetition (80%)**: Most of the requests have already been sent to the server.

Metrics recorded: 
- **Average Latency (ms)**: Mean duration across all requests.
- **Score (Weighted Latency)**: Latency × priority, averaged.
- **First-Time Request Latency (ms)**: For unique/new requests (that need to be bruteforced).
- **Repeated Request Latency (ms)**: For repeated/duplicate requests (that should be stored in cache).

**NOTE: How the metric calculations are timed**
- **THIS DOES NOT TAKE INTO ACCOUNT THE SEND/RECV TIME AND THEREFORE ISNT BASED ON THE "assignment score" GIVEN AT THE END OF THE RUN (more on that in the conclusion)**
- **Start**: Immediately before dispatching the request to either bruteforce or cache lookup.
- **End**: Immediately after the answer is computed, found by the cache, or a mixture of both (ie bruteforced and added to cache).
## 4. Results
### 0% Repetition — Baseline vs Cached (No Bloom)

| Metric                     | Baseline       | Cached (No Bloom) |
|---------------------------|----------------|-------------------|
| Average Latency (ms)      | 576.58         | 576.05            |
| Score (Weighted Latency)  | 741.05         | 739.05            |
| First-Time Latency (ms)   | N/A        | N/A            |
| Repeated Latency (ms)     | N/A         | N/A             |

### 0% Repetition — Baseline vs Cached (With Bloom)

| Metric                     | Baseline       | Cached (With Bloom) |
|---------------------------|----------------|----------------------|
| Average Latency (ms)      | 576.58         | 579.52               |
| Score (Weighted Latency)  | 741.05         | 746.57               |
| First-Time Latency (ms)   | N/A         | N/A               |
| Repeated Latency (ms)     | N/A         | N/A                |

###  Low Repetition (20%) — Baseline vs Cached (No Bloom)

| Metric                     | Baseline       | Cached (No Bloom) |
|---------------------------|----------------|-------------------|
| Average Latency (ms)      | 587.18         | 512.80            |
| Score (Weighted Latency)  | 747.24         | 671.04            |
| First-Time Latency (ms)   | 584.72         | 596.28            |
| Repeated Latency (ms)     | 607.37         | 258.57            |

###  Low Repetition (20%) — Baseline vs Cached (With Bloom)

| Metric                     | Baseline       | Cached (With Bloom) |
|---------------------------|----------------|----------------------|
| Average Latency (ms)      | 587.18         | 507.79               |
| Score (Weighted Latency)  | 747.24         | 665.60               |
| First-Time Latency (ms)   | 584.72         | 590.45               |
| Repeated Latency (ms)     | 607.37         | 260.16               |

###  High Repetition (80%) — Baseline vs Cached (No Bloom)

| Metric                     | Baseline       | Cached (No Bloom) |
|---------------------------|----------------|-------------------|
| Average Latency (ms)      | 509.79         | 146.02            |
| Score (Weighted Latency)  | 660.07         | 202.07            |
| First-Time Latency (ms)   | 741.99         | 768.49            |
| Repeated Latency (ms)     | 475.64         | 63.35             |

### High Repetition (80%) — Baseline vs Cached (With Bloom)

| Metric                     | Baseline       | Cached (With Bloom) |
|---------------------------|----------------|----------------------|
| Average Latency (ms)      | 509.79         | 152.08               |
| Score (Weighted Latency)  | 660.07         | 208.46               |
| First-Time Latency (ms)   | 741.99         | 800.39               |
| Repeated Latency (ms)     | 475.64         | 63.61                |

### Visualizations

####  No Repetition (0%)

- **Baseline VS Cache (no Bloom Filter)**
    - ![Image](image/baseline-cache-norep-histogram-duration.png)
    - ![Image](image/baseline-cache-norep-scatter-duration.png)
    - ![Image](image/baseline-cache-norep-score-by-priority.png)
- **Baseline VS Cache (with Bloom Filter)**
    - ![Image](image/baseline-bloom-norep-histogram-duration.png)
    - ![Image](image/baseline-bloom-norep-scatter-duration.png)
    - ![Image](image/baseline-bloom-norep-score-by-priority.png)

####  Low Repetition (20%)
- **Baseline VS Cache (no Bloom Filter)**
    - ![Image](image/baseline-cache-lowrep-histogram-duration.png)
    - ![Image](image/baseline-cache-lowrep-scatter-duration.png)
    - ![Image](image/baseline-cache-lowrep-score-by-priority.png)
- **Baseline VS Cache (with Bloom Filter)**
    - ![Image](image/baseline-bloom-lowrep-histogram-duration.png)
    - ![Image](image/baseline-bloom-lowrep-scatter-duration.png)
    - ![Image](image/baseline-bloom-lowrep-score-by-priority.png)

####  High Repetition (80%)
- **Baseline VS Cache (no Bloom Filter)**
    - ![Image](image/baseline-cache-highrep-histogram-duration.png)
    - ![Image](image/baseline-cache-highrep-scatter-duration.png)
    - ![Image](image/baseline-cache-highrep-score-by-priority.png)
- **Baseline VS Cache (with Bloom Filter)**  
    - ![Image](image/baseline-bloom-highrep-histogram-duration.png)
    - ![Image](image/baseline-bloom-highrep-scatter-duration.png)
    - ![Image](image/baseline-bloom-highrep-score-by-priority.png)

## 5. Analysis

- **Caching consistently reduced repeated request latency**, even under low repetition.
- **Bloom filter integration minimal gains** over plain caching in low-repetition scenarios, might need additional testing.
- **High repetition amplified caching benefits**, with dramatic reductions in latency.
- **The bloom filter's performance under high repetition** was nearly identical to plain caching, which follows allowing with its main purpose of avoiding unnecessary lookups in low-repetition environments (like at 0% and 20%).
- **First-time latency remained high across all setups**, confirming that bruteforce cost (atleast for the first run) is unavoidable.

## 6. Conclusion

Caching improves performance and benchmark score, especially when requests repeat frequently. Bloom filters provides additional efficiency by trying to avoid unnecessary cache probes through early exits of search, though data shows its impact was neglible in all the repetition layers when compared to regular caching. Future work is needed to improve the caching method, possible looking into LRU, FIFO, and Radix trees.

Its important to note that the "assignment scores" (the score generated by Xefa's client) still show the baseline beating the cache (with and without bloom). This indicates that there must be additional bottleneck(s) with send/recv or priorities on the elsewhere that we probably need to address. Once we can fix these bottleneck(s), we should see a benefit for including the cache over the baseline.