#include "core/advanced_predictor.hpp"
#include "core/feature_engineer.hpp"
#include "core/risk_engine.hpp"
#include "util/lock_free_spsc_queue.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <thread>
#include <vector>

namespace {

using Clock = std::chrono::high_resolution_clock;

std::vector<PricePoint> make_history(std::size_t count)
{
    std::vector<PricePoint> history;
    history.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        const double drift = static_cast<double>(i % 17) * 0.00005;
        const double stress = (i % 97 == 0) ? -0.004 : 0.0;
        history.emplace_back(1.0 + drift + stress,
                             100000.0 + static_cast<double>(i % 11) * 7500.0,
                             3.0 + static_cast<double>(i % 5));
    }
    return history;
}

double percentile(std::vector<double> values, double p)
{
    if (values.empty()) {
        return 0.0;
    }
    std::sort(values.begin(), values.end());
    const std::size_t index = static_cast<std::size_t>(
        (p / 100.0) * static_cast<double>(values.size() - 1));
    return values[index];
}

void run_queue_throughput_benchmark()
{
    constexpr int item_count = 250000;
    LockFreeSpscQueue<PricePoint, 4096> queue;
    std::atomic<bool> producer_done{false};
    std::atomic<int> consumed{0};

    const auto start = Clock::now();

    std::thread producer([&]() {
        for (int i = 0; i < item_count; ++i) {
            PricePoint point(1.0 + static_cast<double>(i % 13) * 0.0001,
                             1000.0 + static_cast<double>(i % 100),
                             5.0);
            while (!queue.try_push(point)) {
                std::this_thread::yield();
            }
        }
        producer_done.store(true, std::memory_order_release);
    });

    std::thread consumer([&]() {
        PricePoint point;
        while (!producer_done.load(std::memory_order_acquire) || !queue.empty()) {
            if (queue.try_pop(point)) {
                consumed.fetch_add(1, std::memory_order_relaxed);
            } else {
                std::this_thread::yield();
            }
        }
    });

    producer.join();
    consumer.join();

    const auto end = Clock::now();
    const double elapsed_seconds =
        std::chrono::duration<double>(end - start).count();
    const double throughput = static_cast<double>(consumed.load()) / elapsed_seconds;

    std::cout << "queue_items=" << consumed.load()
              << " queue_elapsed_seconds=" << std::fixed << std::setprecision(6)
              << elapsed_seconds
              << " queue_throughput_points_per_second=" << std::setprecision(2)
              << throughput << '\n';
}

void run_alert_latency_benchmark()
{
    constexpr int iterations = 25000;
    std::vector<PricePoint> history = make_history(96);
    FeatureEngineer feature_engineer;
    AdvancedMLPredictor predictor;
    RiskEngine risk_engine(0.30);
    std::vector<double> latencies_us;
    latencies_us.reserve(iterations);

    OnChainMetrics on_chain;
    on_chain.large_transaction_volume = 650000.0;
    on_chain.whale_activity = 30.0;
    on_chain.protocol_outflows = 250000.0;
    on_chain.reserve_ratio = 0.97;

    ExternalRiskInputs external;
    external.sentiment_score = -0.25;
    external.defi_risk_score = 0.35;
    external.bridge_risk_factor = 0.20;
    external.pattern_similarity = 0.55;

    double probability_sum = 0.0;
    double risk_sum = 0.0;
    for (int i = 0; i < iterations; ++i) {
        history.back().price = 1.0 - static_cast<double>(i % 29) * 0.0005;
        history.back().volume = 200000.0 + static_cast<double>(i % 31) * 4000.0;

        const auto start = Clock::now();
        const RiskAssessment risk = risk_engine.assess(history);
        const FeatureVector features = feature_engineer.calculate(history, on_chain, external);
        const PredictionResult prediction = predictor.predict(features);
        const auto end = Clock::now();

        probability_sum += prediction.probability;
        risk_sum += risk.score;
        latencies_us.push_back(
            std::chrono::duration<double, std::micro>(end - start).count());
    }

    const double avg_latency = std::accumulate(latencies_us.begin(), latencies_us.end(), 0.0) /
                               static_cast<double>(latencies_us.size());

    std::cout << "alert_iterations=" << iterations
              << " alert_avg_us=" << std::fixed << std::setprecision(3)
              << avg_latency
              << " alert_p50_us=" << percentile(latencies_us, 50.0)
              << " alert_p95_us=" << percentile(latencies_us, 95.0)
              << " alert_p99_us=" << percentile(latencies_us, 99.0)
              << " risk_checksum=" << risk_sum
              << " probability_checksum=" << probability_sum
              << '\n';
}

} // namespace

int main()
{
    std::cout << "Stablecoin benchmark\n";
    run_queue_throughput_benchmark();
    run_alert_latency_benchmark();
    return 0;
}
