# Benchmark Results

These results were gathered from the buildable modular implementation with:

```bash
./build/StablecoinBenchmark
```

Latest local run:

```text
Stablecoin benchmark
queue_items=250000 queue_elapsed_seconds=0.029064 queue_throughput_points_per_second=8601765.77
alert_iterations=25000 alert_avg_us=16.772 alert_p50_us=15.379 alert_p95_us=21.782 alert_p99_us=39.364 risk_checksum=3401.796 probability_checksum=15108.440
```

Interpretation:

- The lock-free SPSC queue benchmark moved 250,000 market events at roughly
  8.60M events/sec on the local development host.
- The in-memory alert decision path measured p99 latency in the tens of
  microseconds for risk scoring, feature engineering, and prediction.
- These numbers cover the in-process decision path. They do not include external
  REST/WebSocket network latency.

Benchmarks should be regenerated on the target machine before quoting absolute
numbers in a production context.
