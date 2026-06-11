#pragma once

#include "core/replay_price_feed.hpp"

#include <cstddef>
#include <vector>

struct ThresholdMetrics {
    double threshold = 0.0;
    std::size_t labeled_records = 0;
    std::size_t true_positives = 0;
    std::size_t false_positives = 0;
    std::size_t true_negatives = 0;
    std::size_t false_negatives = 0;

    double precision() const;
    double recall() const;
    double f1_score() const;
};

class ReplayBacktester {
public:
    static std::vector<ThresholdMetrics> run(
        const std::vector<ReplayRecord>& records,
        const std::vector<double>& thresholds);
};
