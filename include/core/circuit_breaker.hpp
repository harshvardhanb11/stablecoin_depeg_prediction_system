#pragma once

#include <chrono>

enum class CircuitState {
    Closed,
    Open,
    HalfOpen
};

class CircuitBreaker {
public:
    CircuitBreaker(int failure_threshold,
                   std::chrono::milliseconds open_interval);

    bool allow_request();
    void record_success();
    void record_failure();

    CircuitState state();
    int failure_count() const;

private:
    int failure_threshold_;
    std::chrono::milliseconds open_interval_;
    int failure_count_ = 0;
    CircuitState state_ = CircuitState::Closed;
    std::chrono::steady_clock::time_point opened_at_{};

    void transition_to_open();
};
