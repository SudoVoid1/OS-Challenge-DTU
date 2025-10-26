# Caching Experiment (With Bloom Filter)

## 1. Question

If we implement caching with a bloom filter, can we reduce latency even further in the low/no repetition cases. 
## 2. Hypothesis

Caching at high repetition rates already shows a reduced latency. By adding a Bloom Filter we can reduce the latency on low-repetition clients by quickly identifying and rejecting new requests. Reducing the amount of time we probe (search) the cache for something that doesnt exist yet.

## 3. Experiment Design

Three implementations were compared:

- **Reference Server**: TODO
- **Baseline (our current implementation)**: All requests are brute-forced.
- **Cached (No Bloom)**: Caches results using a linear-probing hash table.
- **Cached (With Bloom)**: Usings a linear-probing hash table, but adds a Bloom filter to more efficiently identify unseen hashes (ie. ends search early).

Each implementation was tested under three repetition scenarios:

- **No Repetition (0%)**: No matching requests 
    - run-client-milestone-norep.sh
- **Low Repetition (20%)**: Acouple matching requests have been sent to the server.
    - run-client-milestone.sh
- **High Repetition (80%)**: Most of the requests have already been sent to the server.
    - run-client-milestone-highrep.sh

Metrics recorded: 
- **NOTE**: The following are just measurement of the caching/bruteforcing logic not the overall send/recv latency of the server. See [here](#a-calculations) for how the metrics were timed.
- **Average Latency (ms)**: Mean duration across all requests.
- **Weighted Latency**: Latency × priority, averaged.
- **First-Time Request Latency (ms)**: For unique/new requests (that need to be bruteforced).
- **Repeated Request Latency (ms)**: For repeated/duplicate requests (that should be stored in cache).

**How the metric's were timed** {#a-calculations}
- **Start**: Immediately before dispatching the request to either bruteforce or cache lookup.
- **End**: Immediately after the answer is computed, found by the cache, or a mixture of both (ie bruteforced and added to cache).

## 4.1 Results (only caching/bruteforce logic)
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

## Visualizations (only caching/bruteforce logic)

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

## 4.2 Results (based on provided score/latency)
###

|Rep %      | Baseline       | Cached (No Bloom) | Cached (With Bloom) |
|-----------|----------------|-------------------|---------------------|
|  0%   | 1,976,092        | 2,188,159          | 2,333,941 |
|  20%    | 2,582,482        | 1,287,667          | 1,262,300 |
|  80%    | 966,363       | 682,078          | 262,037 |

## Visualizations (based on provided score/latency)

### Weigthed Latency Over Time (score given by Xefa's client)

#### No Repetition (0%)
 ![Image](image/norep_combined_weighted_latency.png)

####  Low Repetition (20%)
 ![Image](image/20rep_combined_weighted_latency.png)

####  High Repetition (80%)
 ![Image](image/80rep_combined_weighted_latency.png)

### Top 50 Weighted Latencies
No Repetition (0%)
- **Baseline**
    - ![Image](image/norep-baseline_top_50_weighted_latencies.png)
- **Cache (No Bloom)**
    - ![Image](image/norep-cache-nobloom_top_50_weighted_latencies.png)
- **Cache (With Bloom)**
    - ![Image](image/norep-cache-withbloom_top_50_weighted_latencies.png)

####  Low Repetition (20%)
- **Baseline**
    - ![Image](image/20rep-baseline_top_50_weighted_latencies.png)
- **Cache (No Bloom)**
    - ![Image](image/20rep-cache-nobloom_top_50_weighted_latencies.png)
- **Cache (With Bloom)**
    - ![Image](image/20rep-cache-withbloom_top_50_weighted_latencies.png)

####  High Repetition (80%)
- **Baseline**
    - ![Image](image/80rep-baseline_top_50_weighted_latencies.png)
- **Cache (No Bloom)**
    - ![Image](image/80rep-cache-nobloom_top_50_weighted_latencies.png)
- **Cache (With Bloom)**
    - ![Image](image/80rep-cache-withbloom_top_50_weighted_latencies.png)



## 5. Analysis

- **Caching consistently reduced repeated request latency**, even under low repetition.
- **Bloom filter provided minimal gains** over plain caching in low-repetition scenarios. Which shouldn't be the case, this data warrant additional testing.
- **High repetition amplified caching benefits**, with dramatic reductions in latency.
- **Caching performance at no repetition was on par with the baseline**, proving minimal/no downside for implmentation.
- **The bloom filter's performance under high repetition** was much better than plain caching, which is inconsistent with its intended purpose.
- **First-time latency remained high across all setups**, confirming that the bruteforce cost (atleast for the first run) is unavoidable.

## 6. Conclusion

This experiment demonstrates that caching significantly improves performance in workloads with repeated requests, reducing both average latency and weighted score. Additionally, the data shows that as the repetition percentage increases the benefits of caching only become more noticable. For example, the tests with 80% repetition showed that repeated request latency with cachine dropped to only ~65 ms from the baseline of ~475 ms.

Surprisingly, the Bloom filter showed the best performance gains under high repetition, despite being designed to optimize the low repetition cases. This suggest that it's either ineffiective for these types of hashs, or the setup/configuration is wrong. More tweaking is needed so that it can provide gains in both the HIGH and LOW repetition cases.

Most importantly, data showed that caching introduced minimal overhead even in the absence of repetition. In the 0% repetition case, where every request would need to be bruteforced, both caching implementations performed identical or nearly identical to the baseline. Further proving that implmenting some form of caching provides minimal to no performance penality, even when repetition is low/non-existent.

