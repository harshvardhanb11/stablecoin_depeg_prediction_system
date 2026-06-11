#include "core/risk_engine.hpp"

#include "util/statistics.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace {

double clamp01(double value)
{
    return std::max(0.0, std::min(1.0, value));
}

} // namespace

RiskEngine::RiskEngine(double alert_threshold)
    : alert_threshold_(clamp01(alert_threshold))
{
}

RiskAssessment RiskEngine::assess(const std::vector<PricePoint>& history) const
{
    if (history.empty()) {
        throw std::invalid_argument("risk assessment requires at least one price point");
    }

    std::vector<double> prices;
    prices.reserve(history.size());
    for (const auto& point : history) {
        prices.push_back(point.price);
    }

    const PricePoint& latest = history.back();

    RiskAssessment assessment;
    assessment.latest_price = latest.price;
    assessment.peg_deviation = std::abs(latest.price - 1.0);
    assessment.volatility = Statistics::standard_deviation(prices);
    assessment.liquidity_risk = latest.liquidity <= 0.0
        ? 1.0
        : clamp01(1.0 / latest.liquidity);

    const double deviation_component = clamp01(assessment.peg_deviation / 0.05);
    const double volatility_component = clamp01(assessment.volatility / 0.02);

    assessment.score = clamp01(
        0.65 * deviation_component +
        0.25 * volatility_component +
        0.10 * assessment.liquidity_risk
    );
    assessment.level = classify(assessment.score);

    if (assessment.peg_deviation >= 0.01) {
        assessment.reasons.push_back("price is more than 1% away from the peg");
    }
    if (assessment.volatility >= 0.005) {
        assessment.reasons.push_back("recent prices are volatile");
    }
    if (assessment.liquidity_risk >= 0.5) {
        assessment.reasons.push_back("reported liquidity is weak");
    }
    if (assessment.score >= alert_threshold_) {
        assessment.reasons.push_back("risk score crossed the configured alert threshold");
    }

    return assessment;
}

double RiskEngine::alert_threshold() const
{
    return alert_threshold_;
}

const char* RiskEngine::to_string(RiskLevel level)
{
    switch (level) {
        case RiskLevel::Low:
            return "low";
        case RiskLevel::Medium:
            return "medium";
        case RiskLevel::High:
            return "high";
        case RiskLevel::Critical:
            return "critical";
    }
    return "unknown";
}

RiskLevel RiskEngine::classify(double score)
{
    if (score >= 0.80) {
        return RiskLevel::Critical;
    }
    if (score >= 0.55) {
        return RiskLevel::High;
    }
    if (score >= 0.30) {
        return RiskLevel::Medium;
    }
    return RiskLevel::Low;
}
