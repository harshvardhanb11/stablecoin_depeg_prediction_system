#pragma once

#include "core/risk_engine.hpp"

#include <string>

class AlertManager {
public:
    explicit AlertManager(double threshold);

    bool should_alert(const RiskAssessment& assessment) const;
    std::string format_alert(const std::string& symbol,
                             const RiskAssessment& assessment) const;

private:
    double threshold_;
};
