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
- **First-Time Request Latency (ms)**: For unique requests.
- **Repeated Request Latency (ms)**: For repeated requests.

**NOTE: How the metric calculations we made**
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
- **Bloom filter integration offered modest gains** over plain caching in low-repetition scenarios.
- **High repetition amplified caching benefits**, with dramatic reductions in latency.
- **The bloom filter's performance under high repetition** was nearly identical to plain caching, confirming that its main benefit is avoiding unnecessary lookups in low-repetition environments (like at 0% and 20%).
- **First-time latency remained high across all setups**, confirming that bruteforce cost (atleast for the first run) is unavoidable.

## 6. Conclusion

Caching improves performance and benchmark score, especially when requests repeat frequently. Bloom filters provide additional efficiency by avoiding unnecessary cache probes, though their impact is modest under high repetition. Future work could explore priority-aware caching and multi-threaded bruteforce to further reduce first-time latency.
