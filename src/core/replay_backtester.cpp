#include "core/replay_backtester.hpp"

#include "core/risk_engine.hpp"

#include <map>
#include <stdexcept>
#include <vector>

namespace {

struct ScoredLabel {
    double score = 0.0;
    bool expected_alert = false;
};

std::vector<ScoredLabel> score_labeled_records(
    const std::vector<ReplayRecord>& records)
{
    RiskEngine engine(1.0);
    std::map<std::string, std::vector<PricePoint>> histories;
    std::vector<ScoredLabel> scored;

    for (const ReplayRecord& record : records) {
        auto& history = histories[record.symbol];
        history.push_back(record.point);

        if (!record.has_expected_alert) {
            continue;
        }

        const RiskAssessment assessment = engine.assess(history);
        scored.push_back(ScoredLabel{assessment.score, record.expected_alert});
    }

    return scored;
}

} // namespace

double ThresholdMetrics::precision() const
{
    const std::size_t denominator = true_positives + false_positives;
    return denominator == 0 ? 0.0 : static_cast<double>(true_positives) /
                                      static_cast<double>(denominator);
}

double ThresholdMetrics::recall() const
{
    const std::size_t denominator = true_positives + false_negatives;
    return denominator == 0 ? 0.0 : static_cast<double>(true_positives) /
                                      static_cast<double>(denominator);
}

double ThresholdMetrics::f1_score() const
{
    const double p = precision();
    const double r = recall();
    return (p + r) == 0.0 ? 0.0 : (2.0 * p * r) / (p + r);
}

std::vector<ThresholdMetrics> ReplayBacktester::run(
    const std::vector<ReplayRecord>& records,
    const std::vector<double>& thresholds)
{
    if (thresholds.empty()) {
        throw std::invalid_argument("at least one threshold is required");
    }

    const std::vector<ScoredLabel> scored = score_labeled_records(records);
    std::vector<ThresholdMetrics> results;
    results.reserve(thresholds.size());

    for (double threshold : thresholds) {
        if (threshold < 0.0 || threshold > 1.0) {
            throw std::invalid_argument("thresholds must be between 0.0 and 1.0");
        }

        ThresholdMetrics metrics;
        metrics.threshold = threshold;
        metrics.labeled_records = scored.size();

        for (const ScoredLabel& item : scored) {
            const bool predicted_alert = item.score >= threshold;
            if (predicted_alert && item.expected_alert) {
                ++metrics.true_positives;
            } else if (predicted_alert && !item.expected_alert) {
                ++metrics.false_positives;
            } else if (!predicted_alert && item.expected_alert) {
                ++metrics.false_negatives;
            } else {
                ++metrics.true_negatives;
            }
        }

        results.push_back(metrics);
    }

    return results;
}
