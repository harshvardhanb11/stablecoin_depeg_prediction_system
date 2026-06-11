#include "core/event_pipeline.hpp"

#include <algorithm>

namespace {

const std::vector<PricePoint>& empty_history()
{
    static const std::vector<PricePoint> history;
    return history;
}

} // namespace

MarketDataPipeline::MarketDataPipeline(double alert_threshold)
    : risk_engine_(alert_threshold)
{
}

bool MarketDataPipeline::try_ingest(const MarketEvent& event)
{
    if (queue_.try_push(event)) {
        ++stats_.accepted;
        return true;
    }

    ++stats_.dropped;
    return false;
}

std::size_t MarketDataPipeline::drain(std::size_t max_events)
{
    std::size_t processed = 0;
    MarketEvent event;
    while (processed < max_events && queue_.try_pop(event)) {
        process_event(event);
        ++processed;
    }

    return processed;
}

const std::vector<PricePoint>& MarketDataPipeline::history_for(const std::string& symbol) const
{
    const auto iter = histories_.find(symbol);
    return iter == histories_.end() ? empty_history() : iter->second;
}

const PipelineStats& MarketDataPipeline::stats() const
{
    return stats_;
}

void MarketDataPipeline::process_event(const MarketEvent& event)
{
    auto& history = histories_[event.symbol];
    history.push_back(event.point);
    if (history.size() > MaxHistory) {
        history.erase(history.begin(),
                      history.begin() + static_cast<std::ptrdiff_t>(history.size() - MaxHistory));
    }

    stats_.last_score = risk_engine_.assess(history).score;
    ++stats_.processed;
}
