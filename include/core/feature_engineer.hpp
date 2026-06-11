#pragma once

#include "util/price_point.hpp"

#include <vector>

struct OnChainMetrics {
    double large_transaction_volume = 0.0;
    double whale_activity = 0.0;
    double protocol_outflows = 0.0;
    double reserve_ratio = 1.0;
};

struct ExternalRiskInputs {
    double sentiment_score = 0.0;
    double defi_risk_score = 0.0;
    double bridge_risk_factor = 0.0;
    double pattern_similarity = 0.0;
};

struct FeatureVector {
    double price_deviation = 0.0;
    double volatility_short = 0.0;
    double volatility_medium = 0.0;
    double volatility_long = 0.0;
    double volume_ratio_short = 1.0;
    double volume_ratio_long = 1.0;
    double liquidity_risk = 0.0;
    double price_momentum_short = 0.0;
    double price_momentum_long = 0.0;
    double volume_momentum_short = 0.0;
    double large_tx_volume_risk = 0.0;
    double whale_activity_risk = 0.0;
    double protocol_outflow_risk = 0.0;
    double reserve_ratio_risk = 0.0;
    double sentiment_risk = 0.0;
    double defi_risk_score = 0.0;
    double bridge_risk_factor = 0.0;
    double pattern_similarity = 0.0;

    std::vector<double> as_vector() const;
};

class FeatureEngineer {
public:
    FeatureVector calculate(const std::vector<PricePoint>& prices,
                            const OnChainMetrics& on_chain = {},
                            const ExternalRiskInputs& external = {}) const;

private:
    static double volatility(const std::vector<PricePoint>& prices,
                             std::size_t window);
    static double volume_ratio(const std::vector<PricePoint>& prices,
                               std::size_t recent_window,
                               std::size_t baseline_window);
    static double price_momentum(const std::vector<PricePoint>& prices,
                                 std::size_t lookback);
    static double volume_momentum(const std::vector<PricePoint>& prices,
                                  std::size_t lookback);
};
