#include "app/tracker_app.hpp"

#include "core/alert_manager.hpp"
#include "core/coingecko_price_feed.hpp"
#include "core/data_ingestion.hpp"
#include "core/exchange_price_feed.hpp"
#include "core/replay_backtester.hpp"
#include "core/replay_price_feed.hpp"
#include "core/replay_report.hpp"
#include "core/risk_engine.hpp"
#include "core/sample_price_feed.hpp"

#include <chrono>
#include <iomanip>
#include <iostream>
#include <map>
#include <memory>
#include <stdexcept>
#include <thread>
#include <utility>

namespace {

std::vector<std::string> default_symbols(DataSourceKind source)
{
    if (source == DataSourceKind::Exchange) {
        return {"USDC", "USDT", "DAI"};
    }
    return {"USDC", "USDT", "DAI", "FRAX", "BUSD"};
}

const char* source_label(DataSourceKind source)
{
    switch (source) {
        case DataSourceKind::CoinGecko:
            return "coingecko";
        case DataSourceKind::Sample:
            return "sample";
        case DataSourceKind::Exchange:
            return "exchange";
    }
    return "unknown";
}

std::unique_ptr<IDataSource> make_data_source(DataSourceKind source)
{
    switch (source) {
        case DataSourceKind::Sample:
            return std::make_unique<SamplePriceFeed>();
        case DataSourceKind::Exchange:
            return std::make_unique<ExchangePriceFeed>();
        case DataSourceKind::CoinGecko:
            return std::make_unique<CoinGeckoPriceFeed>();
    }
    throw std::invalid_argument("unknown data source");
}

struct SnapshotRow {
    std::string symbol;
    PricePoint point;
    RiskAssessment assessment;
    bool alerted = false;
};

void print_compact_tui(const std::vector<SnapshotRow>& rows,
                       const char* source,
                       double threshold,
                       int iteration,
                       int total_iterations)
{
    std::cout << "Stablecoin monitor"
              << " | source=" << source
              << " | threshold=" << std::fixed << std::setprecision(2) << threshold
              << " | iteration=" << iteration << "/" << total_iterations
              << "\n";
    std::cout << "symbol  price     dev      score    level     alert  volume        liquidity\n";

    for (const SnapshotRow& row : rows) {
        std::cout << std::left << std::setw(7) << row.symbol
                  << std::right << std::fixed << std::setprecision(4)
                  << std::setw(8) << row.assessment.latest_price
                  << std::setw(9) << row.assessment.peg_deviation
                  << std::setw(9) << row.assessment.score
                  << "  " << std::left << std::setw(8)
                  << RiskEngine::to_string(row.assessment.level)
                  << std::setw(7) << (row.alerted ? "yes" : "no")
                  << std::right << std::setprecision(0)
                  << std::setw(12) << row.point.volume
                  << std::setw(14) << row.point.liquidity
                  << "\n";
    }
}

} // namespace

TrackerApp::TrackerApp(double riskThreshold,
                       std::vector<std::string> symbols,
                       DataSourceKind dataSource,
                       std::string replayFile,
                       bool compactTui,
                       int iterations,
                       int intervalMs)
    : risk_threshold_(riskThreshold),
      symbols_(symbols.empty() ? default_symbols(dataSource) : std::move(symbols)),
      data_source_(dataSource),
      replay_file_(std::move(replayFile)),
      compact_tui_(compactTui),
      iterations_(iterations),
      interval_ms_(intervalMs)
{
    if (iterations_ < 1) {
        throw std::invalid_argument("iterations must be at least 1");
    }
    if (interval_ms_ < 0) {
        throw std::invalid_argument("interval-ms must not be negative");
    }
}

void TrackerApp::run()
{
    if (!replay_file_.empty()) {
        run_replay();
        return;
    }

    run_latest_snapshot();
}

void TrackerApp::run_latest_snapshot()
{
    RiskEngine risk_engine(risk_threshold_);
    AlertManager alert_manager(risk_engine.alert_threshold());
    std::unique_ptr<IDataSource> source = make_data_source(data_source_);
    DataIngestion ingestion(std::move(source));

    std::cout << "Stablecoin depeg monitor\n";
    std::cout << "Data source: " << source_label(data_source_) << "\n";
    std::cout << "Alert threshold: " << std::fixed << std::setprecision(2)
              << risk_engine.alert_threshold() << "\n\n";

    for (int iteration = 1; iteration <= iterations_; ++iteration) {
        const auto latest_prices = ingestion.fetch_latest(symbols_);
        std::vector<SnapshotRow> rows;
        rows.reserve(latest_prices.size());

        for (const auto& item : latest_prices) {
            const auto& symbol = item.first;
            const auto& point = item.second;
            const std::vector<PricePoint> history = {point};
            const RiskAssessment assessment = risk_engine.assess(history);
            const bool alerted = alert_manager.should_alert(assessment);

            performance_.record_processed_point();
            if (alerted) {
                performance_.record_alert();
            }

            rows.push_back(SnapshotRow{symbol, point, assessment, alerted});
        }

        if (compact_tui_) {
            print_compact_tui(rows, source_label(data_source_), risk_engine.alert_threshold(),
                              iteration, iterations_);
        } else {
            for (const SnapshotRow& row : rows) {
                std::cout << std::fixed << std::setprecision(4)
                          << row.symbol
                          << " price=" << row.assessment.latest_price
                          << " score=" << row.assessment.score
                          << " level=" << RiskEngine::to_string(row.assessment.level)
                          << "\n";

                if (row.alerted) {
                    std::cout << alert_manager.format_alert(row.symbol, row.assessment) << "\n";
                }
            }
        }

        if (iteration < iterations_) {
            std::this_thread::sleep_for(std::chrono::milliseconds(interval_ms_));
        }
    }
}

void TrackerApp::run_replay()
{
    RiskEngine risk_engine(risk_threshold_);
    AlertManager alert_manager(risk_engine.alert_threshold());
    ReplayPriceFeed replay(replay_file_);
    ReplayReport report;
    std::map<std::string, std::vector<PricePoint>> histories;

    std::cout << "Stablecoin depeg monitor\n";
    std::cout << "Data source: replay\n";
    std::cout << "Replay file: " << replay_file_ << "\n";
    std::cout << "Alert threshold: " << std::fixed << std::setprecision(2)
              << risk_engine.alert_threshold() << "\n\n";

    for (const ReplayRecord& record : replay.records()) {
        auto& history = histories[record.symbol];
        history.push_back(record.point);
        const RiskAssessment assessment = risk_engine.assess(history);
        performance_.record_processed_point();

        std::cout << std::fixed << std::setprecision(4)
                  << record.symbol
                  << " price=" << assessment.latest_price
                  << " score=" << assessment.score
                  << " level=" << RiskEngine::to_string(assessment.level);
        if (!record.timestamp.empty()) {
            std::cout << " timestamp=" << record.timestamp;
        }
        std::cout << "\n";

        const bool alerted = alert_manager.should_alert(assessment);
        report.observe(record, assessment, alerted);

        if (alerted) {
            performance_.record_alert();
            std::cout << alert_manager.format_alert(record.symbol, assessment) << "\n";
        }
    }

    std::cout << "\nReplay summary\n";
    std::cout << "records=" << report.total_records()
              << " alerts=" << report.total_alerts()
              << " riskiest_symbol=" << report.riskiest_symbol()
              << " max_score=" << std::fixed << std::setprecision(4)
              << report.max_score()
              << "\n";
    if (report.labeled_records() > 0) {
        std::cout << "labeled_records=" << report.labeled_records()
                  << " tp=" << report.true_positives()
                  << " fp=" << report.false_positives()
                  << " tn=" << report.true_negatives()
                  << " fn=" << report.false_negatives()
                  << " precision=" << report.precision()
                  << " recall=" << report.recall()
                  << "\n";

        std::cout << "threshold_sweep\n";
        for (const ThresholdMetrics& metrics :
             ReplayBacktester::run(replay.records(), {0.20, 0.30, 0.40, 0.50})) {
            std::cout << "threshold=" << metrics.threshold
                      << " labeled_records=" << metrics.labeled_records
                      << " tp=" << metrics.true_positives
                      << " fp=" << metrics.false_positives
                      << " tn=" << metrics.true_negatives
                      << " fn=" << metrics.false_negatives
                      << " precision=" << metrics.precision()
                      << " recall=" << metrics.recall()
                      << " f1=" << metrics.f1_score()
                      << "\n";
        }
    }
    for (const auto& item : report.symbols()) {
        const auto& symbol = item.first;
        const auto& stats = item.second;
        std::cout << "symbol=" << symbol
                  << " records=" << stats.records
                  << " alerts=" << stats.alerts
                  << " min_price=" << stats.min_price
                  << " max_score=" << stats.max_score
                  << " max_peg_deviation=" << stats.max_peg_deviation
                  << " worst_level=" << RiskEngine::to_string(stats.worst_level);
        if (!stats.first_timestamp.empty()) {
            std::cout << " first=" << stats.first_timestamp
                      << " last=" << stats.last_timestamp;
        }
        std::cout << "\n";
    }
}

void TrackerApp::print_stats() const
{
    std::cout << "\n" << performance_.summary() << "\n";
}
