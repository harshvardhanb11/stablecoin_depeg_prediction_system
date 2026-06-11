#include "core/replay_report.hpp"

#include <algorithm>

namespace {

int severity(RiskLevel level)
{
    switch (level) {
        case RiskLevel::Low:
            return 0;
        case RiskLevel::Medium:
            return 1;
        case RiskLevel::High:
            return 2;
        case RiskLevel::Critical:
            return 3;
    }
    return 0;
}

} // namespace

void ReplayReport::observe(const ReplayRecord& record,
                           const RiskAssessment& assessment,
                           bool alerted)
{
    ++total_records_;
    if (alerted) {
        ++total_alerts_;
    }
    if (record.has_expected_alert) {
        ++labeled_records_;
        if (alerted && record.expected_alert) {
            ++true_positives_;
        } else if (alerted && !record.expected_alert) {
            ++false_positives_;
        } else if (!alerted && record.expected_alert) {
            ++false_negatives_;
        } else {
            ++true_negatives_;
        }
    }

    ReplaySymbolStats& stats = symbols_[record.symbol];
    if (stats.records == 0) {
        stats.min_price = assessment.latest_price;
        stats.first_timestamp = record.timestamp;
    } else {
        stats.min_price = std::min(stats.min_price, assessment.latest_price);
    }

    ++stats.records;
    if (alerted) {
        ++stats.alerts;
    }
    stats.max_score = std::max(stats.max_score, assessment.score);
    stats.max_peg_deviation = std::max(stats.max_peg_deviation,
                                       assessment.peg_deviation);
    if (severity(assessment.level) > severity(stats.worst_level)) {
        stats.worst_level = assessment.level;
    }
    if (!record.timestamp.empty()) {
        stats.last_timestamp = record.timestamp;
    }

    if (assessment.score > max_score_) {
        max_score_ = assessment.score;
        riskiest_symbol_ = record.symbol;
    }
}

std::size_t ReplayReport::total_records() const
{
    return total_records_;
}

std::size_t ReplayReport::total_alerts() const
{
    return total_alerts_;
}

std::size_t ReplayReport::labeled_records() const
{
    return labeled_records_;
}

std::size_t ReplayReport::true_positives() const
{
    return true_positives_;
}

std::size_t ReplayReport::false_positives() const
{
    return false_positives_;
}

std::size_t ReplayReport::true_negatives() const
{
    return true_negatives_;
}

std::size_t ReplayReport::false_negatives() const
{
    return false_negatives_;
}

double ReplayReport::precision() const
{
    const std::size_t denominator = true_positives_ + false_positives_;
    return denominator == 0 ? 0.0 : static_cast<double>(true_positives_) /
                                      static_cast<double>(denominator);
}

double ReplayReport::recall() const
{
    const std::size_t denominator = true_positives_ + false_negatives_;
    return denominator == 0 ? 0.0 : static_cast<double>(true_positives_) /
                                      static_cast<double>(denominator);
}

double ReplayReport::max_score() const
{
    return max_score_;
}

const std::string& ReplayReport::riskiest_symbol() const
{
    return riskiest_symbol_;
}

const std::map<std::string, ReplaySymbolStats>& ReplayReport::symbols() const
{
    return symbols_;
}
