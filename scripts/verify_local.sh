#!/usr/bin/env bash
set -euo pipefail

CXX="${CXX:-g++}"
OUT_DIR="${TMPDIR:-/tmp}/stablecoin_depeg_verify"

mkdir -p "${OUT_DIR}"

COMMON_FLAGS=(
  -std=c++17
  -Wall
  -Wextra
  -Iinclude
)

echo "Compiling unit tests..."
"${CXX}" "${COMMON_FLAGS[@]}" \
  tests/test_main.cpp \
  tests/test_advanced_predictor.cpp \
  tests/test_circuit_breaker.cpp \
  tests/test_event_pipeline.cpp \
  tests/test_exchange_price_feed.cpp \
  tests/test_feature_engineer.cpp \
  tests/test_lock_free_queue.cpp \
  tests/test_replay_backtester.cpp \
  tests/test_replay_price_feed.cpp \
  tests/test_replay_report.cpp \
  tests/test_risk_engine.cpp \
  tests/test_statistics.cpp \
  src/core/advanced_predictor.cpp \
  src/core/circuit_breaker.cpp \
  src/core/event_pipeline.cpp \
  src/core/exchange_price_feed.cpp \
  src/core/feature_engineer.cpp \
  src/core/replay_backtester.cpp \
  src/core/replay_price_feed.cpp \
  src/core/replay_report.cpp \
  src/core/risk_engine.cpp \
  src/util/statistics.cpp \
  -lcurl \
  -pthread \
  -o "${OUT_DIR}/StablecoinTrackerTests"

echo "Running unit tests..."
"${OUT_DIR}/StablecoinTrackerTests"

echo "Compiling benchmark..."
"${CXX}" "${COMMON_FLAGS[@]}" \
  benchmarks/stablecoin_benchmark.cpp \
  src/core/advanced_predictor.cpp \
  src/core/circuit_breaker.cpp \
  src/core/event_pipeline.cpp \
  src/core/feature_engineer.cpp \
  src/core/replay_price_feed.cpp \
  src/core/risk_engine.cpp \
  src/util/statistics.cpp \
  -pthread \
  -o "${OUT_DIR}/StablecoinBenchmark"

echo "Running benchmark..."
"${OUT_DIR}/StablecoinBenchmark"

echo "Compiling CLI..."
"${CXX}" "${COMMON_FLAGS[@]}" \
  main.cpp \
  src/app/tracker_app.cpp \
  src/core/advanced_predictor.cpp \
  src/core/alert_manager.cpp \
  src/core/circuit_breaker.cpp \
  src/core/coingecko_price_feed.cpp \
  src/core/data_ingestion.cpp \
  src/core/exchange_price_feed.cpp \
  src/core/event_pipeline.cpp \
  src/core/feature_engineer.cpp \
  src/core/performance_monitor.cpp \
  src/core/replay_backtester.cpp \
  src/core/replay_price_feed.cpp \
  src/core/replay_report.cpp \
  src/core/risk_engine.cpp \
  src/core/sample_price_feed.cpp \
  src/util/statistics.cpp \
  -lcurl \
  -pthread \
  -o "${OUT_DIR}/StablecoinTracker"

echo "Running no-network sample demo..."
"${OUT_DIR}/StablecoinTracker" --sample

echo "Running compact TUI sample demo..."
"${OUT_DIR}/StablecoinTracker" --sample --tui --iterations=1

echo "Running no-network replay demo..."
"${OUT_DIR}/StablecoinTracker" --threshold=0.30 --replay=data/sample_replay.csv

echo "Local verification passed."
