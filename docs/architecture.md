# Architecture

This document maps the buildable modular implementation to the larger
multi-source engine design.

## Buildable Core

```text
CLI options
  |
  v
TrackerApp
  |
  +-- CoinGeckoPriceFeed -- REST/libcurl latest-price fetch
  |
  +-- ExchangePriceFeed -- Binance ticker latest-price fetch
  |
  +-- SamplePriceFeed ---- no-network deterministic snapshot
  |
  +-- ReplayPriceFeed ---- timestamped CSV market-data replay
  |
  v
RiskEngine
  |
  +-- AlertManager -------- human-readable alert formatting
  |
  +-- ReplayReport -------- scenario-level replay summary
  |
  +-- ReplayBacktester ---- threshold sweep over labeled replay rows
  |
  +-- PerformanceMonitor -- processed-point and alert counters
```

The buildable core is intentionally small enough to compile and run without
external credentials. It gives reviewers a reliable path to inspect the scoring
logic, CLI behavior, sample mode, replay mode, tests, and benchmark.
Labeled replay rows can be used for threshold sweeps that report precision,
recall, and F1 across candidate alert thresholds.
Latest-snapshot sources share the same `IDataSource` interface, so the live
exchange feed, CoinGecko feed, and deterministic sample feed enter the same risk
engine path. The compact terminal output is an app-level rendering mode over
those source results, not a separate scoring path.

## Event Pipeline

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
  +-- RiskEngine assessment
  +-- alert counter / last score
```

The queue is a bounded single-producer/single-consumer structure backed by
atomic head and tail indexes. The pipeline test covers event ordering,
per-symbol history retention, accepted/processed counters, and bounded risk
scores.

## Feature And Prediction Path

```text
PricePoint history
ExternalRiskInputs
OnChainMetrics
  |
  v
FeatureEngineer
  |
  v
AdvancedMLPredictor
  |
  v
Depeg probability + risk level
```

This path is used by the benchmark to measure in-memory decision latency. It is
also covered by focused unit tests for feature extraction and probability
classification.

## Multi-Source Engine

`multi_source_depeg_engine.cpp` contains the expanded multi-source architecture:

- parallel worker threads for market, on-chain, sentiment, DeFi, bridge, and
  WebSocket-style sources;
- SQLite persistence for selected market and sentiment paths;
- service-level error handling and circuit breakers;
- historical-pattern comparison and an ensemble-style predictor;
- asynchronous alert and notification queues.

The default CMake build focuses on the modular implementation. The multi-source
engine is available behind `STABLECOIN_BUILD_MULTI_SOURCE_ENGINE` for machines
with the optional dependencies installed.
