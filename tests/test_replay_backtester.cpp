#include "core/replay_backtester.hpp"

#include <stdexcept>
#include <vector>

namespace {

void expect(bool condition, const char* message)
{
    if (!condition) {
        throw std::runtime_error(message);
    }
}

ReplayRecord make_record(const std::string& symbol,
                         double price,
                         bool expected_alert)
{
    ReplayRecord record;
    record.symbol = symbol;
    record.point = PricePoint(price, 1000.0, price < 0.99 ? 0.7 : 5.0);
    record.has_expected_alert = true;
    record.expected_alert = expected_alert;
    return record;
}

} // namespace

void run_replay_backtester_tests()
{
    const std::vector<ReplayRecord> records = {
        make_record("USDC", 1.0000, false),
        make_record("USDC", 0.9990, false),
        make_record("USDC", 0.9820, true)
    };

    const std::vector<ThresholdMetrics> metrics =
        ReplayBacktester::run(records, {0.20, 0.30, 0.50});

    expect(metrics.size() == 3, "backtester should return one row per threshold");
    expect(metrics[0].labeled_records == 3, "backtester should count labeled rows");
    expect(metrics[1].true_positives == 1, "threshold 0.30 should catch stressed row");
    expect(metrics[1].false_negatives == 0, "threshold 0.30 should not miss stressed row");
    expect(metrics[1].recall() == 1.0, "backtester should compute recall");
    expect(metrics[2].false_negatives == 1, "higher threshold should miss stressed row");

    bool rejected_bad_threshold = false;
    try {
        (void)ReplayBacktester::run(records, {1.2});
    } catch (const std::invalid_argument&) {
        rejected_bad_threshold = true;
    }
    expect(rejected_bad_threshold, "backtester should reject invalid thresholds");
}
