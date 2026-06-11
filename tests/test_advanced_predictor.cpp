#include "core/advanced_predictor.hpp"

#include <stdexcept>

namespace {

void expect(bool condition, const char* message)
{
    if (!condition) {
        throw std::runtime_error(message);
    }
}

} // namespace

void run_advanced_predictor_tests()
{
    AdvancedMLPredictor predictor;

    FeatureVector calm;
    calm.price_deviation = 0.0002;
    calm.volatility_short = 0.0001;
    calm.volume_ratio_short = 1.0;
    calm.volume_ratio_long = 1.0;
    calm.liquidity_risk = 0.05;
    calm.reserve_ratio_risk = 0.0;
    calm.sentiment_risk = 0.2;

    FeatureVector stressed;
    stressed.price_deviation = 0.045;
    stressed.volatility_short = 0.035;
    stressed.volatility_medium = 0.030;
    stressed.volatility_long = 0.025;
    stressed.volume_ratio_short = 4.0;
    stressed.volume_ratio_long = 2.5;
    stressed.liquidity_risk = 0.9;
    stressed.price_momentum_short = -0.03;
    stressed.large_tx_volume_risk = 0.8;
    stressed.whale_activity_risk = 0.7;
    stressed.protocol_outflow_risk = 0.6;
    stressed.reserve_ratio_risk = 0.7;
    stressed.sentiment_risk = 0.9;
    stressed.defi_risk_score = 0.6;
    stressed.bridge_risk_factor = 0.5;
    stressed.pattern_similarity = 0.8;

    const PredictionResult calm_result = predictor.predict(calm);
    const PredictionResult stressed_result = predictor.predict(stressed);

    expect(calm_result.probability >= 0.0 && calm_result.probability <= 1.0,
           "calm probability should be bounded");
    expect(stressed_result.probability >= 0.0 && stressed_result.probability <= 1.0,
           "stressed probability should be bounded");
    expect(stressed_result.probability > calm_result.probability,
           "stressed feature vector should produce higher depeg probability");
    expect(stressed_result.risk_level != "LOW",
           "stressed feature vector should not classify as low risk");
}
