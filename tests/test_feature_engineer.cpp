#include "core/feature_engineer.hpp"

#include <stdexcept>
#include <vector>

namespace {

void expect(bool condition, const char* message)
{
    if (!condition) {
        throw std::runtime_error(message);
    }
}

} // namespace

void run_feature_engineer_tests()
{
    std::vector<PricePoint> history;
    for (int i = 0; i < 40; ++i) {
        history.emplace_back(1.0 + static_cast<double>(i) * 0.0001,
                             1000.0 + static_cast<double>(i) * 10.0,
                             5.0);
    }
    history.emplace_back(0.982, 5000.0, 0.5);

    FeatureEngineer engineer;
    const FeatureVector features = engineer.calculate(
        history,
        OnChainMetrics{750000.0, 45.0, 250000.0, 0.94},
        ExternalRiskInputs{-0.4, 0.35, 0.20, 0.70});

    expect(features.price_deviation > 0.017, "price deviation feature should reflect depeg move");
    expect(features.volatility_short > 0.0, "volatility feature should be non-zero");
    expect(features.volume_ratio_short > 1.0, "volume ratio should detect recent volume spike");
    expect(features.liquidity_risk > 0.9, "low liquidity should produce high liquidity risk");
    expect(features.reserve_ratio_risk > 0.0, "reserve ratio drift should produce reserve risk");
    expect(features.sentiment_risk > 0.5, "negative sentiment should increase sentiment risk");
    expect(features.as_vector().size() == 18, "feature vector should contain all model inputs");
}
