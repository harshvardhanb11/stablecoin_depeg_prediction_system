#include "core/feature_engineer.hpp"

#include "util/statistics.hpp"

#include <algorithm>
#include <cmath>

namespace {

double clamp01(double value)
{
    return std::max(0.0, std::min(1.0, value));
}

double safe_ratio(double numerator, double denominator, double fallback = 1.0)
{
    if (denominator <= 0.0) {
        return fallback;
    }
    return numerator / denominator;
}

} // namespace

std::vector<double> FeatureVector::as_vector() const
{
    return {
        price_deviation,
        volatility_short,
        volatility_medium,
        volatility_long,
        volume_ratio_short,
        volume_ratio_long,
        liquidity_risk,
        price_momentum_short,
        price_momentum_long,
        volume_momentum_short,
        large_tx_volume_risk,
        whale_activity_risk,
        protocol_outflow_risk,
        reserve_ratio_risk,
        sentiment_risk,
        defi_risk_score,
        bridge_risk_factor,
        pattern_similarity
    };
}

FeatureVector FeatureEngineer::calculate(const std::vector<PricePoint>& prices,
                                         const OnChainMetrics& on_chain,
                                         const ExternalRiskInputs& external) const
{
    FeatureVector features;
    if (prices.empty()) {
        return features;
    }

    const PricePoint& latest = prices.back();
    features.price_deviation = std::abs(latest.price - 1.0);
    features.volatility_short = volatility(prices, 8);
    features.volatility_medium = volatility(prices, 32);
    features.volatility_long = volatility(prices, prices.size());
    features.volume_ratio_short = volume_ratio(prices, 5, 32);
    features.volume_ratio_long = volume_ratio(prices, 16, prices.size());
    features.liquidity_risk = latest.liquidity <= 0.0
        ? 1.0
        : clamp01(1.0 / latest.liquidity);
    features.price_momentum_short = price_momentum(prices, 5);
    features.price_momentum_long = price_momentum(prices, 32);
    features.volume_momentum_short = volume_momentum(prices, 5);

    features.large_tx_volume_risk = clamp01(on_chain.large_transaction_volume / 1'000'000.0);
    features.whale_activity_risk = clamp01(on_chain.whale_activity / 100.0);
    features.protocol_outflow_risk = clamp01(on_chain.protocol_outflows / 1'000'000.0);
    features.reserve_ratio_risk = clamp01(std::abs(1.0 - on_chain.reserve_ratio) / 0.10);

    features.sentiment_risk = clamp01((1.0 - external.sentiment_score) / 2.0);
    features.defi_risk_score = clamp01(external.defi_risk_score);
    features.bridge_risk_factor = clamp01(external.bridge_risk_factor);
    features.pattern_similarity = clamp01(external.pattern_similarity);
    return features;
}

double FeatureEngineer::volatility(const std::vector<PricePoint>& prices,
                                   std::size_t window)
{
    if (prices.size() < 2) {
        return 0.0;
    }

    const std::size_t count = std::min(window, prices.size());
    std::vector<double> returns;
    returns.reserve(count - 1);
    const std::size_t start = prices.size() - count;
    for (std::size_t i = start + 1; i < prices.size(); ++i) {
        if (prices[i - 1].price > 0.0 && prices[i].price > 0.0) {
            returns.push_back(std::log(prices[i].price / prices[i - 1].price));
        }
    }

    return returns.empty() ? 0.0 : Statistics::standard_deviation(returns);
}

double FeatureEngineer::volume_ratio(const std::vector<PricePoint>& prices,
                                     std::size_t recent_window,
                                     std::size_t baseline_window)
{
    if (prices.empty()) {
        return 1.0;
    }

    const std::size_t recent_count = std::min(recent_window, prices.size());
    const std::size_t baseline_count = std::min(baseline_window, prices.size());

    double recent_total = 0.0;
    for (std::size_t i = prices.size() - recent_count; i < prices.size(); ++i) {
        recent_total += prices[i].volume;
    }

    double baseline_total = 0.0;
    for (std::size_t i = prices.size() - baseline_count; i < prices.size(); ++i) {
        baseline_total += prices[i].volume;
    }

    const double recent_avg = recent_total / static_cast<double>(recent_count);
    const double baseline_avg = baseline_total / static_cast<double>(baseline_count);
    return safe_ratio(recent_avg, baseline_avg);
}

double FeatureEngineer::price_momentum(const std::vector<PricePoint>& prices,
                                       std::size_t lookback)
{
    if (prices.size() < 2) {
        return 0.0;
    }

    const std::size_t index = prices.size() > lookback
        ? prices.size() - lookback - 1
        : 0;
    return safe_ratio(prices.back().price - prices[index].price, prices[index].price, 0.0);
}

double FeatureEngineer::volume_momentum(const std::vector<PricePoint>& prices,
                                        std::size_t lookback)
{
    if (prices.size() < 2) {
        return 0.0;
    }

    const std::size_t index = prices.size() > lookback
        ? prices.size() - lookback - 1
        : 0;
    return safe_ratio(prices.back().volume - prices[index].volume, prices[index].volume, 0.0);
}
