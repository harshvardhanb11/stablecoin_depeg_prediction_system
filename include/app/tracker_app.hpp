#pragma once

#include "core/performance_monitor.hpp"

#include <string>
#include <vector>

enum class DataSourceKind {
    CoinGecko,
    Sample,
    Exchange
};

class TrackerApp {
public:
    explicit TrackerApp(double riskThreshold,
                        std::vector<std::string> symbols = {},
                        DataSourceKind dataSource = DataSourceKind::CoinGecko,
                        std::string replayFile = {},
                        bool compactTui = false,
                        int iterations = 1,
                        int intervalMs = 1000);

    void run();
    void print_stats() const;

private:
    double risk_threshold_;
    std::vector<std::string> symbols_;
    DataSourceKind data_source_;
    std::string replay_file_;
    bool compact_tui_;
    int iterations_;
    int interval_ms_;
    PerformanceMonitor performance_;

    void run_latest_snapshot();
    void run_replay();
};
