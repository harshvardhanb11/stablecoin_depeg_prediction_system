#include "core/alert_manager.hpp"

#include <iomanip>
#include <sstream>

AlertManager::AlertManager(double threshold)
    : threshold_(threshold)
{
}

bool AlertManager::should_alert(const RiskAssessment& assessment) const
{
    return assessment.score >= threshold_;
}

std::string AlertManager::format_alert(const std::string& symbol,
                                       const RiskAssessment& assessment) const
{
    std::ostringstream out;
    out << std::fixed << std::setprecision(4)
        << "ALERT " << symbol
        << " level=" << RiskEngine::to_string(assessment.level)
        << " score=" << assessment.score
        << " price=" << assessment.latest_price
        << " peg_deviation=" << assessment.peg_deviation
        << " volatility=" << assessment.volatility;

    if (!assessment.reasons.empty()) {
        out << " reasons=";
        for (std::size_t i = 0; i < assessment.reasons.size(); ++i) {
            if (i != 0) {
                out << "; ";
            }
            out << assessment.reasons[i];
        }
    }

    return out.str();
}
