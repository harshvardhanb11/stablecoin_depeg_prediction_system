#include "core/circuit_breaker.hpp"

#include <algorithm>
#include <stdexcept>

CircuitBreaker::CircuitBreaker(int failure_threshold,
                               std::chrono::milliseconds open_interval)
    : failure_threshold_(failure_threshold),
      open_interval_(open_interval)
{
    if (failure_threshold_ <= 0) {
        throw std::invalid_argument("failure threshold must be positive");
    }
}

bool CircuitBreaker::allow_request()
{
    if (state_ == CircuitState::Closed || state_ == CircuitState::HalfOpen) {
        return true;
    }

    const auto now = std::chrono::steady_clock::now();
    if (now - opened_at_ >= open_interval_) {
        state_ = CircuitState::HalfOpen;
        return true;
    }

    return false;
}

void CircuitBreaker::record_success()
{
    failure_count_ = 0;
    state_ = CircuitState::Closed;
}

void CircuitBreaker::record_failure()
{
    ++failure_count_;
    if (failure_count_ >= failure_threshold_) {
        transition_to_open();
    }
}

CircuitState CircuitBreaker::state()
{
    (void)allow_request();
    return state_;
}

int CircuitBreaker::failure_count() const
{
    return failure_count_;
}

void CircuitBreaker::transition_to_open()
{
    state_ = CircuitState::Open;
    opened_at_ = std::chrono::steady_clock::now();
}
