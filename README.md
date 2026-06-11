# Stablecoin Depeg Prediction Engine

A C++17 real-time risk engine for detecting stablecoin depegs from live market
feeds, replayable stress scenarios, and benchmarked low-latency alert
pipelines.

It combines deterministic replay testing, explainable risk scoring, provider
fault tolerance, and one-command local verification for unit tests, benchmark
output, sample alerts, and labeled USDC depeg replay.

## Terminal Dashboard Preview

![Terminal dashboard preview](docs/images/tui_dashboard.png)

## System Snapshot

| Signal | Evidence |
| --- | --- |
| Systems programming | C++17 modular backend, CMake, Docker, Makefile |
| Market-data integration | CoinGecko REST/libcurl, Binance ticker feed, unified `IDataSource` |
| Low-latency event path | Lock-free SPSC queue, 8.37M in-memory events/sec |
| Alert latency | 7.45 μs average, 10.9 μs p99 local decision path |
| Deterministic validation | CSV replay, labeled scenarios, threshold sweep, precision/recall/F1 |
| Fault tolerance | Circuit breaker implementation with tested state transitions |
| Reproducible verification | `make verify` runs tests, benchmark, sample demo, replay demo, and backtest |

## Highlights

- C++17 modular backend architecture.
- Live CoinGecko REST/libcurl and Binance ticker ingestion.
- Unified `IDataSource` abstraction for live, sample, and replay sources.
- Lock-free SPSC queue for in-memory event processing.
- Deterministic replay and threshold backtesting engine.
- Explainable peg-risk scoring with alert reasons.
- Circuit breaker fault tolerance.
- SQLite-backed persistence paths in the provider-mode engine.
- Performance benchmark suite with latency percentiles.
- Fully reproducible local verification through `make verify`.

## Core Implementation

- `main.cpp` is the CLI entry point for sample, replay, and live data modes.
- `multi_source_depeg_engine.cpp` contains the provider-mode engine with
  REST/WebSocket ingestion, provider failover, alerting, and SQLite-backed
  persistence.
- `src/` and `include/` contain the modular core used by the tests and local
  verification workflow.

## Latest Verification

```bash
make verify
```

Latest local benchmark from that workflow:

| Metric | Result |
| --- | --- |
| Queue throughput | 8.37M events/sec |
| Alert average latency | 7.45 μs |
| Alert p50 | 6.88 μs |
| Alert p95 | 9.83 μs |
| Alert p99 | 10.9 μs |

The benchmark measures the in-memory market-event handoff and alert decision
path. Network latency is intentionally excluded so the core engine path can be
evaluated independently.

## Depeg Alert Proof

Replay mode runs a labeled USDC stress scenario through the same risk engine
used by live and sample sources:

```bash
./build/StablecoinTracker --replay=data/sample_replay.csv --threshold=0.30
```

Excerpt from the latest verification run:

```text
USDC price=0.9820 score=0.4239 level=medium timestamp=2026-01-01T00:00:03Z
ALERT USDC level=medium score=0.4239 price=0.9820 peg_deviation=0.0180 volatility=0.0072
reasons=price is more than 1% away from the peg; recent prices are volatile; reported liquidity is weak; risk score crossed the configured alert threshold

Replay summary
records=9 alerts=1 riskiest_symbol=USDC max_score=0.4239
labeled_records=9 tp=1 fp=0 tn=8 fn=0 precision=1.0000 recall=1.0000
```

## Why This Fits Trading Infrastructure

This project demonstrates patterns commonly used in quantitative trading,
market-data, and infrastructure systems:

- Low-latency event processing.
- Lock-free inter-thread communication.
- Real-time market-data ingestion.
- Deterministic replay and simulation.
- Fault-tolerant provider management.
- Performance benchmarking and latency analysis.
- Explainable signal generation.
- Data-intensive backend engineering.
- Reproducible validation instead of manual demo steps.

## Architecture

### Buildable Core

```text
Market data source
        |
        +--> CoinGecko REST/libcurl
        +--> Binance ticker feed
        +--> deterministic sample source
        +--> timestamped replay CSV
        |
        v
    IDataSource
        |
        v
    TrackerApp
        |
        v
    RiskEngine
        |
        +--> AlertManager
        +--> ReplayReport
        +--> ReplayBacktester
        +--> PerformanceMonitor
```

### Low-Latency Event Path

```text
MarketEvent producer
        |
        v
LockFreeSpscQueue<MarketEvent>
        |
        v
MarketDataPipeline::drain()
        |
        +--> per-symbol history
        +--> risk assessment
        +--> alert accounting
```

### Feature And Risk Pipeline

```text
Price history
    +
Volume
    +
Liquidity
    +
External risk inputs
    +
On-chain metrics
        |
        v
FeatureEngineer
        |
        v
AdvancedMLPredictor
        |
        v
Depeg probability + risk classification
```

## Core Features

### Market Data

- Live CoinGecko REST integration using libcurl.
- Live Binance ticker ingestion.
- Unified `IDataSource` interface.
- Offline deterministic sample mode.
- Replayable historical market-stress datasets.

### Risk Detection

- Peg deviation analysis.
- Volatility monitoring.
- Liquidity pressure detection.
- Risk probability scoring.
- Risk classification.
- Human-readable alert reasons.

### Replay And Validation

- Timestamped CSV replay engine.
- Optional `expected_alert` labels in replay rows.
- Scenario-level replay summaries.
- Precision, recall, and F1 measurement.
- Threshold sweep backtesting.
- Deterministic scenario reproduction.

### Infrastructure

- Lock-free SPSC event pipeline.
- Circuit breaker with closed, open, and half-open states.
- Concurrent provider-mode processing model.
- SQLite persistence support for selected provider-mode data paths.
- CMake-based build system.
- Docker support.
- Lightweight C++ unit-test runner with no GoogleTest dependency.

## Repository Layout

```text
main.cpp                         CLI entry point
include/                         Public headers for app, core, and utilities
src/                             Modular implementation
tests/                           Focused unit tests
benchmarks/stablecoin_benchmark.cpp
                                 Queue and alert-path benchmark
data/sample_replay.csv           Timestamped labeled replay scenario
scripts/verify_local.sh          No-env verification script
Makefile                         Convenience targets
multi_source_depeg_engine.cpp    Provider-mode REST/WebSocket/SQLite engine
docs/architecture.md             Component and event-flow notes
docs/benchmark_results.md        Benchmark output and interpretation
docs/technical_report.md         Longer technical design notes
docs/images/tui_dashboard.png    README dashboard preview
Dockerfile                       Reproducible build/test container
CMakeLists.txt                   CMake build
CMakePresets.json                Build presets
```

## Quick Start

The default verification path requires only:

- C++17 compiler.
- libcurl development headers.

No API keys, exchange credentials, SQLite setup, or WebSocket dependencies are
required for the default verification path.

Run the full verification workflow:

```bash
make verify
```

This executes:

- unit tests;
- performance benchmark;
- no-network sample-mode demo;
- compact terminal dashboard demo;
- replay-mode demo;
- labeled threshold validation;
- threshold sweep backtesting.

Equivalent direct script:

```bash
bash scripts/verify_local.sh
```

## Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

## Usage

### Sample Mode

```bash
./build/StablecoinTracker --sample
```

### Replay Mode

```bash
./build/StablecoinTracker \
  --replay=data/sample_replay.csv \
  --threshold=0.30
```

### Live CoinGecko Monitoring

```bash
./build/StablecoinTracker \
  --coin=USDC \
  --coin=DAI \
  --threshold=0.30
```

### Live Binance Monitoring

```bash
./build/StablecoinTracker \
  --exchange \
  --tui \
  --iterations=3 \
  --interval-ms=1000
```

The exchange mode defaults to USDC, USDT, and DAI. Additional exchange symbols
can be passed with `--coin` when a Binance ticker mapping exists.

### Terminal Dashboard

```bash
./build/StablecoinTracker --sample --tui
```

## Testing

Run all tests after building with CMake:

```bash
ctest --test-dir build --output-on-failure
```

Or execute the complete verification workflow:

```bash
make verify
```

### Test Coverage

- Statistics utilities.
- Risk scoring.
- Alert threshold logic.
- Feature extraction.
- Risk classification.
- Lock-free queue ordering.
- Concurrent event handoff.
- Event ingestion pipeline.
- Circuit breaker transitions.
- Exchange ticker parsing.
- Replay CSV parsing.
- Replay reporting.
- Threshold-sweep backtesting.

## Benchmark

Run:

```bash
./build/StablecoinBenchmark
```

Latest benchmark result:

```text
Stablecoin benchmark
queue_items=250000 queue_elapsed_seconds=0.029852 queue_throughput_points_per_second=8374613.20
alert_iterations=25000 alert_avg_us=7.449 alert_p50_us=6.875 alert_p95_us=9.834 alert_p99_us=10.875 risk_checksum=3401.796 probability_checksum=15108.440
```

Interpretation:

- About 8.37M in-memory events/sec through the queue benchmark.
- About 10.9 μs p99 alert latency for the local decision path.
- Includes risk scoring, feature engineering, and probability classification.
- Excludes network latency to isolate core engine performance.

## Replay Example

Input:

```csv
timestamp,symbol,price,volume,liquidity,expected_alert
2026-01-01T00:00:00Z,USDC,1.0000,1200000,5.0,normal
2026-01-01T00:00:03Z,USDC,0.9820,6200000,0.7,alert
2026-01-01T00:00:08Z,FRAX,0.9890,1500000,0.8,normal
```

Output excerpt:

```text
Replay summary
records=9 alerts=1 riskiest_symbol=USDC max_score=0.4239
labeled_records=9 tp=1 fp=0 tn=8 fn=0 precision=1.0000 recall=1.0000
threshold_sweep
threshold=0.2000 labeled_records=9 tp=1 fp=1 tn=7 fn=0 precision=0.5000 recall=1.0000 f1=0.6667
threshold=0.3000 labeled_records=9 tp=1 fp=0 tn=8 fn=0 precision=1.0000 recall=1.0000 f1=1.0000
threshold=0.4000 labeled_records=9 tp=1 fp=0 tn=8 fn=0 precision=1.0000 recall=1.0000 f1=1.0000
threshold=0.5000 labeled_records=9 tp=0 fp=0 tn=8 fn=1 precision=0.0000 recall=0.0000 f1=0.0000
symbol=USDC records=4 alerts=1 min_price=0.9820 max_score=0.4239 max_peg_deviation=0.0180 worst_level=medium first=2026-01-01T00:00:00Z last=2026-01-01T00:00:03Z
```

The sample replay is intentionally small so the alert path can be inspected end
to end. The important point is the mechanism: replayed observations run through
the same risk engine, labels are evaluated, and threshold tradeoffs are visible.

## Docker

Build:

```bash
docker build -t stablecoin-tracker .
```

Run:

```bash
docker run --rm stablecoin-tracker ./build/StablecoinTracker --sample

docker run --rm stablecoin-tracker \
  ./build/StablecoinTracker \
  --replay=data/sample_replay.csv \
  --threshold=0.30
```

## Engineering Notes

- Throughput numbers refer only to the in-memory event-processing path.
- Alert latency measurements exclude network operations.
- Network providers are intentionally outside benchmark scope.
- Replay labels demonstrate validation mechanics on a small scenario.
- Larger labeled historical datasets would be required for rigorous predictive
  model evaluation.
- The default build focuses on the modular implementation; the larger
  `multi_source_depeg_engine.cpp` file captures the extended provider-mode
  architecture.

## Roadmap

- Larger labeled replay datasets.
- Multi-threaded benchmark profiles.
- Additional exchange integrations.
- Exchange failover and redundancy support.
- Historical order-book replay support.
- Prometheus/Grafana observability integration.

## Verification

```bash
make verify
```

A single command builds the project, executes tests, runs benchmarks, validates
replay scenarios, and demonstrates both sample and live-compatible execution
paths.
