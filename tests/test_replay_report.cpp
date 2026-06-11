#include "core/replay_report.hpp"

#include <stdexcept>

namespace {

void expect(bool condition, const char* message)
{
    if (!condition) {
        throw std::runtime_error(message);
    }
}

ReplayRecord make_record(const std::string& timestamp,
                         const std::string& symbol,
                         double price,
                         bool has_label,
                         bool expected_alert)
{
    ReplayRecord record;
    record.timestamp = timestamp;
    record.symbol = symbol;
    record.point = PricePoint(price, 1000.0, 1.0);
    record.has_expected_alert = has_label;
    record.expected_alert = expected_alert;
    return record;
}

} // namespace

void run_replay_report_tests()
{
    ReplayReport report;

    RiskAssessment calm;
    calm.latest_price = 1.0;
    calm.score = 0.05;
    calm.peg_deviation = 0.0;
    calm.level = RiskLevel::Low;

    RiskAssessment stressed;
    stressed.latest_price = 0.982;
    stressed.score = 0.42;
    stressed.peg_deviation = 0.018;
    stressed.level = RiskLevel::Medium;

    report.observe(make_record("2026-01-01T00:00:00Z", "USDC", 1.0, true, false),
                   calm,
                   false);
    report.observe(make_record("2026-01-01T00:00:01Z", "USDC", 0.982, true, true),
                   stressed,
                   true);

    expect(report.total_records() == 2, "replay report should count records");
    expect(report.total_alerts() == 1, "replay report should count alerts");
    expect(report.labeled_records() == 2, "replay report should count labels");
    expect(report.true_positives() == 1, "replay report should count true positives");
    expect(report.true_negatives() == 1, "replay report should count true negatives");
    expect(report.false_positives() == 0, "replay report should count false positives");
    expect(report.false_negatives() == 0, "replay report should count false negatives");
    expect(report.precision() == 1.0, "replay report should compute precision");
    expect(report.recall() == 1.0, "replay report should compute recall");
    expect(report.riskiest_symbol() == "USDC", "replay report should track riskiest symbol");
    expect(report.max_score() == stressed.score, "replay report should track max score");

    const auto found = report.symbols().find("USDC");
    expect(found != report.symbols().end(), "replay report should store per-symbol stats");
    expect(found->second.records == 2, "replay report should count per-symbol rows");
    expect(found->second.alerts == 1, "replay report should count per-symbol alerts");
    expect(found->second.min_price == 0.982, "replay report should track min price");
    expect(found->second.worst_level == RiskLevel::Medium,
           "replay report should track worst risk level");
    expect(found->second.first_timestamp == "2026-01-01T00:00:00Z",
           "replay report should track first timestamp");
    expect(found->second.last_timestamp == "2026-01-01T00:00:01Z",
           "replay report should track last timestamp");
}
