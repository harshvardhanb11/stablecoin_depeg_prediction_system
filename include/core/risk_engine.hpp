#pragma once

#include "util/price_point.hpp"

#include <string>
#include <vector>

enum class RiskLevel {
    Low,
    Medium,
    High,
    Critical
};

struct RiskAssessment {
    double score = 0.0;
    double latest_price = 1.0;
    double peg_deviation = 0.0;
    double volatility = 0.0;
    double liquidity_risk = 0.0;
    RiskLevel level = RiskLevel::Low;
    std::vector<std::string> reasons;
};

class RiskEngine {
public:
    explicit RiskEngine(double alert_threshold);

    RiskAssessment assess(const std::vector<PricePoint>& history) const;
    double alert_threshold() const;

    static const char* to_string(RiskLevel level);

private:
    double alert_threshold_;

    static RiskLevel classify(double score);
};
