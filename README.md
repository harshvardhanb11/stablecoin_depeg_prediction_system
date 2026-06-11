# Stablecoin Depeg Prediction Engine

A C++17 trading infrastructure project for monitoring stablecoin peg risk using live market data, deterministic replay testing, explainable risk scoring, and a low-latency event-processing pipeline.

The system supports live REST-based market data ingestion, replaying historical market stress scenarios, threshold backtesting, provider fault tolerance through circuit breakers, and performance benchmarking.

---

## Highlights

* C++17 modular backend architecture
* Live CoinGecko and Binance market-data ingestion
* Lock-free SPSC queue for event processing
* Deterministic replay and backtesting engine
* Explainable peg-risk scoring
* Circuit breaker fault tolerance
* SQLite-backed persistence layer
* Performance benchmark suite
* Fully reproducible local verification (`make verify`)

---

## Performance

Latest benchmark results:

| Metric                | Result           |
| --------------------- | ---------------- |
| Queue Throughput      | 8.60M events/sec |
| Alert Average Latency | 16.8 μs          |
| Alert p50             | 15.4 μs          |
| Alert p95             | 21.8 μs          |
| Alert p99             | 39.4 μs          |

The benchmark measures the in-memory market-event processing and alert decision path. Network latency is intentionally excluded so core engine performance can be evaluated independently.

---

## Why This Project Is Relevant To Trading Infrastructure

This project demonstrates several patterns commonly used in quantitative trading and market-data systems:

* Low-latency event processing
* Lock-free inter-thread communication
* Real-time market-data ingestion
* Deterministic replay and simulation
* Fault-tolerant provider management
* Performance benchmarking and latency analysis
* Explainable signal generation
* Data-intensive backend engineering

---

## Architecture

### High-Level Architecture

```text
                   +------------------+
                   | Market Data Feed |
                   +------------------+
                             |
         +-------------------+-------------------+
         |                                       |
         v                                       v
 CoinGecko REST                         Binance Ticker
         |                                       |
         +-------------------+-------------------+
                             |
                             v
                      IDataSource
                             |
                             v
                   LockFreeSpscQueue
                             |
                             v
                    MarketDataPipeline
                             |
          +------------------+------------------+
          |                                     |
          v                                     v
      RiskEngine                         AlertManager
          |
          +------------------+
          |                  |
          v                  v
 ReplayBacktester   PerformanceMonitor
```

### Event Processing Path

```text
MarketEvent Producer
        |
        v
LockFreeSpscQueue<MarketEvent>
        |
        v
MarketDataPipeline::drain()
        |
        +--> Symbol History
        +--> Risk Assessment
        +--> Alert Generation
```

### Feature Pipeline

```text
Price History
      +
Volume
      +
Liquidity
      +
External Risk Inputs
      +
On-Chain Metrics
        |
        v
FeatureEngineer
        |
        v
RiskClassifier
        |
        v
Risk Probability + Classification
```

---

## Core Features

### Market Data

* Live CoinGecko REST integration using libcurl
* Live Binance ticker ingestion
* Unified `IDataSource` abstraction
* Offline deterministic sample mode
* Replayable historical datasets

### Risk Detection

* Peg deviation analysis
* Volatility monitoring
* Liquidity pressure detection
* Explainable alert generation
* Risk probability scoring
* Risk classification

### Replay & Validation

* Timestamped CSV replay engine
* Labeled scenario evaluation
* Precision, Recall, and F1 measurement
* Threshold sweep backtesting
* Deterministic scenario reproduction

### Infrastructure

* Lock-free SPSC event pipeline
* Circuit breaker implementation
* Concurrent processing model
* SQLite persistence support
* CMake-based build system
* Docker support

---

## Repository Layout

```text
main.cpp                         CLI entry point

include/                         Public headers
src/                             Core implementation

tests/                           Unit tests
benchmarks/stablecoin_benchmark.cpp

data/sample_replay.csv

scripts/verify_local.sh

Makefile

multi_source_depeg_engine.cpp

docs/architecture.md
docs/benchmark_results.md
docs/technical_report.md

Dockerfile
CMakeLists.txt
CMakePresets.json
```

---

## Quick Start

The default verification path requires only:

* C++17 compiler
* libcurl development headers

No API keys, exchange credentials, SQLite setup, or WebSocket dependencies are required.

Run the full verification workflow:

```bash
make verify
```

This executes:

* Unit tests
* Performance benchmark
* Sample-mode demo
* Replay-mode demo
* Threshold validation
* Backtesting workflow

Equivalent script:

```bash
bash scripts/verify_local.sh
```

---

## Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

---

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

### Terminal Dashboard

```bash
./build/StablecoinTracker --sample --tui
```

---

## Testing

Run all tests:

```bash
ctest --test-dir build --output-on-failure
```

Or execute the complete verification workflow:

```bash
make verify
```

### Test Coverage

* Statistics utilities
* Risk scoring
* Alert threshold logic
* Feature extraction
* Risk classification
* Lock-free queue ordering
* Concurrent event handoff
* Event ingestion pipeline
* Circuit breaker transitions
* Exchange ticker parsing
* Replay CSV parsing
* Replay reporting
* Threshold-sweep backtesting

---

## Benchmark

Run:

```bash
./build/StablecoinBenchmark
```

Latest benchmark result:

```text
Stablecoin benchmark

queue_items=250000
queue_elapsed_seconds=0.029064
queue_throughput_points_per_second=8601765.77

alert_iterations=25000
alert_avg_us=16.772
alert_p50_us=15.379
alert_p95_us=21.782
alert_p99_us=39.364

risk_checksum=3401.796
probability_checksum=15108.440
```

### Interpretation

* ~8.6M in-memory events/sec throughput
* ~39 μs p99 alert latency
* Includes feature engineering and risk classification
* Excludes network latency to isolate engine performance

---

## Replay Example

Input:

```csv
timestamp,symbol,price,volume,liquidity,expected_alert
2026-01-01T00:00:00Z,USDC,1.0000,1200000,5.0,normal
2026-01-01T00:00:03Z,USDC,0.9820,6200000,0.7,alert
2026-01-01T00:00:08Z,FRAX,0.9890,1500000,0.8,normal
```

Output:

```text
Replay summary

records=9
alerts=1
riskiest_symbol=USDC
max_score=0.4239

labeled_records=9
tp=1
fp=0
tn=8
fn=0

precision=1.0000
recall=1.0000

threshold_sweep

threshold=0.2000
precision=0.5000
recall=1.0000
f1=0.6667

threshold=0.3000
precision=1.0000
recall=1.0000
f1=1.0000

threshold=0.5000
precision=0.0000
recall=0.0000
f1=0.0000
```

---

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

---

## Engineering Notes

* Throughput numbers refer only to the in-memory event-processing path.
* Alert latency measurements exclude network operations.
* Network providers are intentionally outside benchmark scope.
* Replay labels demonstrate validation mechanics rather than production-grade model accuracy.
* Larger historical datasets would be required for rigorous predictive evaluation.

---

## Roadmap

* Larger labeled replay datasets
* Multi-threaded benchmark profiles
* Additional exchange integrations
* Exchange failover and redundancy support
* Historical order-book replay support
* Prometheus/Grafana observability integration

---

## Verification

```bash
make verify
```

A single command builds the project, executes tests, runs benchmarks, validates replay scenarios, and demonstrates both sample and live-compatible execution paths.
