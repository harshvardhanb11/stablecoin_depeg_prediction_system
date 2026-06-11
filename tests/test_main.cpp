#include <exception>
#include <iostream>

void run_risk_engine_tests();
void run_statistics_tests();
void run_feature_engineer_tests();
void run_advanced_predictor_tests();
void run_lock_free_queue_tests();
void run_event_pipeline_tests();
void run_circuit_breaker_tests();
void run_replay_backtester_tests();
void run_replay_price_feed_tests();
void run_replay_report_tests();
void run_exchange_price_feed_tests();

int main()
{
    try {
        run_risk_engine_tests();
        run_statistics_tests();
        run_feature_engineer_tests();
        run_advanced_predictor_tests();
        run_lock_free_queue_tests();
        run_event_pipeline_tests();
        run_circuit_breaker_tests();
        run_replay_backtester_tests();
        run_replay_price_feed_tests();
        run_replay_report_tests();
        run_exchange_price_feed_tests();
    } catch (const std::exception& ex) {
        std::cerr << "Test failed: " << ex.what() << '\n';
        return 1;
    }

    std::cout << "All tests passed\n";
    return 0;
}
