#pragma once

#include "core/risk_engine.hpp"
#include "util/lock_free_spsc_queue.hpp"
#include "util/price_point.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

struct MarketEvent {
    std::string symbol;
    PricePoint point;
};

struct PipelineStats {
    std::uint64_t accepted = 0;
    std::uint64_t dropped = 0;
    std::uint64_t processed = 0;
    double last_score = 0.0;
};

class MarketDataPipeline {
public:
    explicit MarketDataPipeline(double alert_threshold = 0.30);

    bool try_ingest(const MarketEvent& event);
    std::size_t drain(std::size_t max_events);

    const std::vector<PricePoint>& history_for(const std::string& symbol) const;
    const PipelineStats& stats() const;

private:
    static constexpr std::size_t QueueCapacity = 8192;
    static constexpr std::size_t MaxHistory = 512;

    LockFreeSpscQueue<MarketEvent, QueueCapacity> queue_;
    std::unordered_map<std::string, std::vector<PricePoint>> histories_;
    RiskEngine risk_engine_;
    PipelineStats stats_;

    void process_event(const MarketEvent& event);
};
