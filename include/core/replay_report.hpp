#pragma once

#include "core/replay_price_feed.hpp"
#include "core/risk_engine.hpp"

#include <cstddef>
#include <map>
#include <string>

struct ReplaySymbolStats {
    std::size_t records = 0;
    std::size_t alerts = 0;
    double min_price = 0.0;
    double max_score = 0.0;
    double max_peg_deviation = 0.0;
    RiskLevel worst_level = RiskLevel::Low;
    std::string first_timestamp;
    std::string last_timestamp;
};

class ReplayReport {
public:
    void observe(const ReplayRecord& record,
                 const RiskAssessment& assessment,
                 bool alerted);

    std::size_t total_records() const;
    std::size_t total_alerts() const;
    std::size_t labeled_records() const;
    std::size_t true_positives() const;
    std::size_t false_positives() const;
    std::size_t true_negatives() const;
    std::size_t false_negatives() const;
    double precision() const;
    double recall() const;
    double max_score() const;
    const std::string& riskiest_symbol() const;
    const std::map<std::string, ReplaySymbolStats>& symbols() const;

private:
    std::size_t total_records_ = 0;
    std::size_t total_alerts_ = 0;
    std::size_t labeled_records_ = 0;
    std::size_t true_positives_ = 0;
    std::size_t false_positives_ = 0;
    std::size_t true_negatives_ = 0;
    std::size_t false_negatives_ = 0;
    double max_score_ = 0.0;
    std::string riskiest_symbol_;
    std::map<std::string, ReplaySymbolStats> symbols_;
};
