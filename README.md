# Stablecoin Depeg Prediction Engine

A C++17 trading-infrastructure project for monitoring stablecoin peg risk,
integrating REST/WebSocket-capable market-data ingestion, replaying market
stress scenarios, scoring alert risk, and benchmarking the in-memory event path.
The system is designed to be easy for an infrastructure or trading-systems
reviewer to evaluate: one command builds the tests, runs the benchmark, and
demonstrates both sample and replay modes without API keys.

```bash
make verify
```

Latest local verification:

```text
queue_items=250000 queue_elapsed_seconds=0.029064 queue_throughput_points_per_second=8601765.77
alert_iterations=25000 alert_avg_us=16.772 alert_p50_us=15.379 alert_p95_us=21.782 alert_p99_us=39.364
```

The benchmark covers the in-process market-event handoff and alert decision
path. External REST/WebSocket network latency is intentionally excluded so the
core engine path can be measured directly.

## What It Does

Stablecoin depegs can develop quickly when liquidity leaves the market, reserve
confidence drops, or trading activity concentrates around stressed venues. This
engine models the monitoring loop behind an automated risk system:

- ingest price, volume, and liquidity observations;
- fetch live exchange ticker data through the same `IDataSource` interface as
  sample and replay paths;
- maintain per-symbol history;
- compute deterministic peg-risk scores;
- attach human-readable alert reasons;
- isolate unstable providers with circuit breakers;
- persist selected provider-mode data paths through SQLite;
- replay timestamped market scenarios;
- evaluate labeled replay rows with precision, recall, and F1;
- sweep thresholds to compare false positives and missed alerts;
- render a compact terminal monitoring table for latest snapshots;
- benchmark throughput and alert-path latency.

The project is intentionally systems-heavy rather than dashboard-heavy. The main
focus is C++ backend design, data movement, deterministic evaluation, and
performance evidence.

## Why It Fits Trading Infrastructure

This project exercises several skills that matter for C++ infrastructure and
trading systems:

- **Low-latency event path**: bounded lock-free SPSC queue for market-event
  handoff, plus a benchmark that reports throughput and latency percentiles.
- **Real-time feed integration**: live REST/libcurl price ingestion in the
  verified core, live exchange ticker ingestion through the same source
  interface, and a WebSocket-capable provider worker in the advanced
  multi-source engine.
- **Concurrent processing**: worker-thread provider mode plus a lock-free
  event pipeline in the core benchmark path.
- **Deterministic replay**: timestamped CSV replay lets the same risk engine run
  against repeatable stress scenarios.
- **Threshold validation**: labeled replay rows produce TP/FP/TN/FN, precision,
  recall, and F1 so alert thresholds can be evaluated rather than guessed.
- **Explainable risk scoring**: alerts include peg deviation, volatility,
  liquidity pressure, and the reason the configured threshold was crossed.
- **Resilient signal generation**: circuit breaker state management is
  implemented and unit tested, and provider-mode storage includes SQLite-backed
  persistence for selected market and sentiment data paths.
- **Build discipline**: CMake, Dockerfile, CI workflow, Makefile targets, and a
  no-env verification script are included.
- **Reviewability**: modules are small enough to inspect quickly, with focused
  tests for each core component.

## Architecture

```text
CLI
 |
 v
TrackerApp
 |
 +-- CoinGeckoPriceFeed  live REST/libcurl latest-price fetch
 +-- ExchangePriceFeed   live Binance ticker latest-price fetch
 +-- SamplePriceFeed     no-network deterministic snapshot
 +-- ReplayPriceFeed     timestamped CSV market-data replay
 |
 v
RiskEngine
 |
 +-- AlertManager        explainable alert formatting
 +-- ReplayReport        scenario-level replay summary
 +-- ReplayBacktester    threshold sweep over labeled rows
 +-- PerformanceMonitor  processed-point and alert counters
```

Event-processing path:

```text
MarketEvent producer
 |
 v
LockFreeSpscQueue<MarketEvent>
 |
 v
MarketDataPipeline::drain()
 |
 +-- per-symbol history
 +-- risk assessment
 +-- alert accounting
```

Feature and prediction path:

```text
Price history + volume/liquidity + external risk inputs + on-chain metrics
 |
 v
FeatureEngineer
 |
 v
AdvancedMLPredictor
 |
 v
depeg probability + risk classification
```

## Core Capabilities

- C++17 modular backend with explicit component boundaries.
- Live CoinGecko REST/libcurl price fetches.
- Live Binance ticker feed through the same `IDataSource` interface.
- No-network sample mode for reliable demos.
- Compact terminal monitoring table with repeated latest-snapshot polling.
- Timestamped CSV replay mode for deterministic market-stress evaluation.
- Optional `expected_alert` labels in replay data.
- Replay summaries with total records, alert counts, riskiest symbol, per-symbol
  min price, max risk score, max peg deviation, worst risk level, first
  timestamp, and last timestamp.
- Precision/recall validation for labeled replay scenarios.
- Threshold sweep backtesting across candidate alert thresholds.
- Risk scoring from peg deviation, volatility, volume, and liquidity.
- Alert reasons that explain why a score crossed the configured threshold.
- Lock-free event pipeline for in-memory market-data transfer.
- Feature engineering across price behavior, volatility, volume, liquidity,
  on-chain metrics, and external risk inputs.
- Probability scoring and risk classification through `AdvancedMLPredictor`.
- Circuit breaker with closed, open, and half-open states.
- Lightweight C++ unit-test runner with no GoogleTest dependency.
- Benchmark executable for throughput and latency evidence.

## Repository Layout

```text
main.cpp                         CLI entry point
include/                         Public headers for app, core, and utilities
src/                             Modular implementation
tests/                           Focused unit tests with a built-in runner
benchmarks/stablecoin_benchmark.cpp
                                 Queue and alert-path benchmark
data/sample_replay.csv           Timestamped labeled replay scenario
scripts/verify_local.sh          No-env verification script
Makefile                         Convenience targets
multi_source_depeg_engine.cpp    Provider-mode REST/WebSocket/SQLite engine
docs/architecture.md             Component and event-flow notes
docs/benchmark_results.md        Benchmark output and interpretation
docs/technical_report.md         Longer technical design notes
Dockerfile                       Reproducible build/test container
CMakeLists.txt                   CMake build
CMakePresets.json                Build presets
```

## Quickstart

The default path requires only a C++17 compiler and libcurl development headers.
It does not require exchange credentials, private env files, SQLite, WebSocket
libraries, or API keys.

```bash
make verify
```

This runs:

- unit tests;
- benchmark;
- no-network sample demo;
- compact TUI sample demo;
- timestamped replay demo with labeled validation and threshold sweep.

Equivalent direct script:

```bash
bash scripts/verify_local.sh
```

## Run The Engine

Build with CMake:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Run a no-network sample:

```bash
./build/StablecoinTracker --sample
```

Replay the included labeled stress scenario:

```bash
./build/StablecoinTracker --replay=data/sample_replay.csv --threshold=0.30
```

Run live CoinGecko checks:

```bash
./build/StablecoinTracker --coin=USDC --coin=DAI --threshold=0.30
```

Run live exchange ticker checks:

```bash
./build/StablecoinTracker --exchange --tui --iterations=3 --interval-ms=1000
```

The exchange mode defaults to USDC, USDT, and DAI. Additional exchange symbols
can be passed with `--coin` when a Binance ticker mapping exists.

Run compact terminal output with any latest-snapshot source:

```bash
./build/StablecoinTracker --sample --tui
```

Run tests:

```bash
ctest --test-dir build --output-on-failure
```

Run the benchmark:

```bash
./build/StablecoinBenchmark
```

## Replay Example

The replay file includes timestamped rows and an `expected_alert` label:

```text
timestamp,symbol,price,volume,liquidity,expected_alert
2026-01-01T00:00:00Z,USDC,1.0000,1200000,5.0,normal
2026-01-01T00:00:03Z,USDC,0.9820,6200000,0.7,alert
2026-01-01T00:00:08Z,FRAX,0.9890,1500000,0.8,normal
```

Replay output includes an alert and validation summary:

```text
Replay summary
records=9 alerts=1 riskiest_symbol=USDC max_score=0.4239
labeled_records=9 tp=1 fp=0 tn=8 fn=0 precision=1.0000 recall=1.0000
threshold_sweep
threshold=0.2000 labeled_records=9 tp=1 fp=1 tn=7 fn=0 precision=0.5000 recall=1.0000 f1=0.6667
threshold=0.3000 labeled_records=9 tp=1 fp=0 tn=8 fn=0 precision=1.0000 recall=1.0000 f1=1.0000
threshold=0.5000 labeled_records=9 tp=0 fp=0 tn=8 fn=1 precision=0.0000 recall=0.0000 f1=0.0000
```

The sample is deliberately small so reviewers can understand it quickly. The
important point is the mechanics: replayed observations run through the same
risk engine, labels are evaluated, and threshold tradeoffs are visible.

## Benchmark

```bash
./build/StablecoinBenchmark
```

Latest local result:

```text
Stablecoin benchmark
queue_items=250000 queue_elapsed_seconds=0.029064 queue_throughput_points_per_second=8601765.77
alert_iterations=25000 alert_avg_us=16.772 alert_p50_us=15.379 alert_p95_us=21.782 alert_p99_us=39.364 risk_checksum=3401.796 probability_checksum=15108.440
```

Interpretation:

- The lock-free queue path processed about 8.60M in-memory events/sec.
- The alert decision path measured p99 latency at about 39.4 microseconds.
- The benchmark includes risk scoring, feature engineering, and probability
  classification.
- The benchmark excludes network calls so engine latency is not mixed with
  provider latency.

## Tests

The test suite covers:

- statistics helpers;
- risk scoring and alert-threshold behavior;
- feature extraction;
- probability scoring and risk classification;
- lock-free queue ordering and concurrent handoff;
- event ingestion and per-symbol history;
- circuit breaker state transitions;
- exchange ticker parsing through an injected no-network HTTP response;
- replay CSV parsing;
- replay summary aggregation;
- labeled threshold-sweep backtesting.

Run everything through:

```bash
make verify
```

## Docker

```bash
docker build -t stablecoin-tracker .
docker run --rm stablecoin-tracker ./build/StablecoinTracker --sample
docker run --rm stablecoin-tracker ./build/StablecoinTracker --replay=data/sample_replay.csv --threshold=0.30
```

## Engineering Notes

- The measured throughput claim is scoped to in-memory event handoff.
- The measured alert-latency claim is scoped to local risk/prediction work.
- Network providers are intentionally outside the benchmark.
- The replay labels demonstrate validation mechanics on a small scenario; broad
  model-quality claims require larger labeled historical datasets.

## Roadmap

- Add broader labeled replay datasets.
- Extend the benchmark with multi-threaded producer/consumer profiles.
- Add exchange failover across multiple public venues.
