#include "core/event_pipeline.hpp"

#include <stdexcept>
#include <string>

namespace {

void expect(bool condition, const char* message)
{
    if (!condition) {
        throw std::runtime_error(message);
    }
}

} // namespace

void run_event_pipeline_tests()
{
    MarketDataPipeline pipeline(0.30);

    for (int i = 0; i < 100; ++i) {
        MarketEvent event;
        event.symbol = "USDC";
        event.point = PricePoint(1.0 - static_cast<double>(i) * 0.0001,
                                 100000.0 + static_cast<double>(i),
                                 5.0);
        expect(pipeline.try_ingest(event), "pipeline should accept event while queue has room");
    }

    const std::size_t drained = pipeline.drain(1000);
    expect(drained == 100, "pipeline should drain all accepted events");
    expect(pipeline.stats().accepted == 100, "pipeline should count accepted events");
    expect(pipeline.stats().processed == 100, "pipeline should count processed events");
    expect(pipeline.history_for("USDC").size() == 100, "pipeline should maintain symbol history");
    expect(pipeline.stats().last_score >= 0.0 && pipeline.stats().last_score <= 1.0,
           "pipeline should produce bounded risk score");
}
