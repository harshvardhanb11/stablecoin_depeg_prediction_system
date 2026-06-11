# Stablecoin Depeg Prediction System - Technical Report

## 1. Architecture Overview and Design Decisions

The system is a C++17 backend application for stablecoin depeg monitoring,
replay, risk scoring, and alert generation. The repository has two layers: a
default modular implementation that builds and verifies locally, and an optional
multi-source engine source that explores the larger multi-source architecture.

- **Modularity**: ingestion, replay, risk scoring, feature extraction,
  prediction, alerting, reporting, backtesting, resilience, and utilities are
  split into focused classes.
- **Replayability**: the buildable CLI supports timestamped CSV replay, labeled
  validation, scenario summaries, and threshold-sweep backtesting.
- **Low-latency event path**: the modular core includes a bounded lock-free SPSC
  queue and event pipeline for in-memory market-event handoff.
- **Multi-source engine**: the multi-source engine includes worker threads for
  market, on-chain, sentiment, DeFi, bridge, and WebSocket-style data paths.
- **Resilience**: the modular core includes a circuit breaker, and the
  multi-source engine includes service-level error handling for unstable endpoints.

Data flows from live/sample/replay sources into per-symbol histories, is scored
by the risk engine, and produces explainable alerts when configured thresholds
are crossed. Selected market and sentiment data paths are persisted to an
embedded SQLite database in the multi-source engine.

## 2. Prediction Model & Financial Methodology

The depeg prediction pipeline is based on feature engineering, historical pattern analysis, and a hybrid machine learning model. The features were chosen to reflect key financial and behavioral drivers of depeg risk.

### 2.1. Model Implementation

- **`FeatureEngineer`**: Extracts quantitative signals from price history,
  volume, liquidity, on-chain metrics, and external risk inputs.
- **`HistoricalPatternAnalyzer`**: Compares current feature profiles with a database of known depeg events (e.g., the March 2023 USDC event) to generate a "pattern similarity" score, adding crucial historical context.
- **`AdvancedMLPredictor`**: A probability scoring layer that combines weighted
  feature signals into a depeg probability and risk classification.
- **`Online Learning`**: The multi-source engine includes a mechanism
  (`update_model_weights`) to adapt feature weights over time based on prediction
  outcomes. The default modular core keeps the predictor deterministic for
  repeatable tests and benchmarks.

### 2.2. Risk Model Methodology

- **Volatility & Price Deviation**: These are the most direct measures of instability. The model tracks volatility over multiple time horizons (1h, 4h, 24h) to distinguish between brief spikes and sustained stress.
- **Volume Ratios & Momentum**: A sudden increase in trading volume relative to its moving average is a primary indicator that large entities may be exiting a position. Volume momentum can signal the start of a bank-run dynamic.
- **On-Chain Supply Changes**: The integration with Etherscan allows the model to track the total supply of a stablecoin. A rapid decrease in supply can indicate large-scale redemptions, putting pressure on reserves and signaling a loss of confidence.
- **Historical Similarity**: This feature is critical. By comparing a current event to the feature profile of the 2023 SVB-induced USDC depeg, the model can recognize similar "black swan" flight-to-safety events that may not be captured by standard volatility metrics alone.

- **Alert System Effectiveness**: The resulting alerts are designed to be effective for analysts by providing not just a risk level, but also the specific contributing factors, allowing for immediate and targeted investigation into the source of the risk.

## 3. Performance Characteristics and Analysis

The system is architected for high-throughput and low-latency environments, with specific design choices made to meet institutional-grade performance targets.

### 3.1. Performance Design

- **Latency**: The decoupled architecture is designed around a low-latency alert
  path. The latest modular benchmark measured p99 in-memory alert decision
  latency at 39.364 microseconds on the local development host.
- **Throughput**: The latest modular benchmark moved 250,000 events through the
  lock-free queue path at about 8.60M events/sec on the local development host.
- **Memory Usage**: The use of `std::vector` and custom, pre-allocated circular buffers minimizes dynamic memory allocation and heap fragmentation. This leads to a stable and predictable memory footprint, which is critical for long-running server applications.
- **Replayability**: The buildable CLI includes deterministic CSV replay for timestamped market-data scenarios, allowing stress cases and depeg sequences to run through the same risk engine as live data. Replay runs produce scenario summaries with alert counts, riskiest symbol, min prices, max scores, max peg deviations, and worst risk level by symbol. When rows include `expected_alert` labels, the report computes TP/FP/TN/FN plus precision and recall for that scenario, and the threshold backtester reports precision, recall, and F1 across candidate alert thresholds.

### 3.2. Performance Analysis & Benchmarks

- **Instrumentation**: The modular implementation reports processed-point and
  alert counters, while replay mode reports TP/FP/TN/FN, precision, recall, and
  threshold-sweep F1 when labeled rows are available. The multi-source engine also
  contains a broader `PerformanceTracker`.

- **Benchmarking**: The repository includes `StablecoinBenchmark`, which reports
  lock-free queue throughput and in-memory alert-path latency percentiles.
  Network latency is intentionally excluded from this benchmark. The latest local
  run is documented in `docs/benchmark_results.md`.

## 4. API and Code Structure

This section serves as the API documentation, outlining the roles of the major classes.

- **`StablecoinDepegMonitor`**: The core orchestrator class that initializes and manages all other components.
- **`DataIngestionManager`**: Manages all data fetching via parallel worker threads.
- **`HistoricalDataManager`**: Handles all interactions with the SQLite database for persistent storage.
- **`FeatureEngineer`**: A pure-logic class that converts raw data into structured, meaningful features.
- **`AdvancedMLPredictor`**: Contains the core ML model; provides methods to predict depeg probability and classify risk levels.
- **`AlertManager`**: Evaluates risk scores against thresholds and generates formatted alert messages.
- **`NotificationManager`**: A background service that would dispatch alerts to external endpoints (e.g., Slack, email).
- **`ErrorHandler`**: Manages the circuit breaker state and logs errors from external services.
- **`PerformanceTracker`**: Accumulates prediction results and calculates accuracy metrics.

## 5. Setup and Build Instructions

### 5.1. Default Dependencies

- C++17 compliant compiler
- CMake 3.16+
- libcurl development headers
- POSIX threads

On Debian/Ubuntu:

```bash
sudo apt-get update
sudo apt-get install -y build-essential cmake libcurl4-openssl-dev
```

### 5.2. No-Env Verification

The fastest public-readiness check is:

```bash
make verify
```

or:

```bash
bash scripts/verify_local.sh
```

This path uses only the default dependencies and runs tests, benchmark, sample
mode, and replay mode without API keys.

### 5.3. CMake Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

### 5.4. Optional Multi-Source Engine Dependencies

The multi-source engine target requires additional packages: `sqlite3`,
`nlohmann-json`, and `websocketpp`.

```bash
cmake -S . -B build-full -DSTABLECOIN_BUILD_MULTI_SOURCE_ENGINE=ON
cmake --build build-full
```

Set `ETHERSCAN_API_KEY` only when running the multi-source engine with live on-chain
queries. If it is not set, the multi-source engine falls back to simulated on-chain
metrics.

## 6. Testing and Validation

The `tests/` directory contains focused unit tests for the buildable modular implementation.

- **Tests Included**:
  - `tests/test_statistics.cpp`: Validates statistical helper calculations.
  - `tests/test_risk_engine.cpp`: Validates risk scoring and alert-threshold behavior.
  - `tests/test_feature_engineer.cpp`: Validates feature extraction from stressed market and external inputs.
  - `tests/test_advanced_predictor.cpp`: Validates probability scoring and risk classification behavior.
  - `tests/test_lock_free_queue.cpp`: Validates lock-free queue ordering and concurrent handoff.
  - `tests/test_event_pipeline.cpp`: Validates event ingestion, draining, and per-symbol history.
  - `tests/test_circuit_breaker.cpp`: Validates service failure isolation and recovery.
  - `tests/test_replay_price_feed.cpp`: Validates deterministic replay CSV parsing, timestamps, and legacy row support.
  - `tests/test_replay_report.cpp`: Validates scenario-level replay summary aggregation.
  - `tests/test_replay_backtester.cpp`: Validates labeled threshold-sweep backtesting.

The included replay CSV is intentionally small and deterministic. It demonstrates
the validation mechanism; broader model-quality claims should be backed by a
larger labeled historical dataset.

- **Execution**:
  ```bash
  make verify
  ```

  or, after a CMake build:

  ```bash
  ctest --test-dir build --output-on-failure
  ```

## 7. Design Trade-offs and Future Improvements

- **Trade-offs**:
  - **SQLite vs. Dedicated Time-Series DB**: SQLite was chosen for its simplicity and zero-dependency nature, making the project self-contained. In a full production system, this would be replaced with a high-performance time-series database like InfluxDB or KDB+ to handle higher write volumes.
  - **REST vs. WebSockets**: The current implementation uses REST APIs for their reliability and ease of integration. For the lowest possible latency, the price feed would be upgraded to a direct WebSocket connection from a cryptocurrency exchange.

- **Future Improvements**:
  - Add labeled historical datasets for broader replay validation.
  - Integrate a live sentiment analysis feed from a news or social media API.
  - Expand the on-chain analysis to include wallet concentration and large transaction tracking from a provider like Glassnode.
  - Develop a front-end visualization dashboard to display risk scores and alerts in real-time.
