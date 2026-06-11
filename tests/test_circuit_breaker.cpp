#include "core/circuit_breaker.hpp"

#include <chrono>
#include <stdexcept>
#include <thread>

namespace {

void expect(bool condition, const char* message)
{
    if (!condition) {
        throw std::runtime_error(message);
    }
}

} // namespace

void run_circuit_breaker_tests()
{
    CircuitBreaker breaker(2, std::chrono::milliseconds(2));

    expect(breaker.allow_request(), "closed circuit should allow requests");
    breaker.record_failure();
    expect(breaker.allow_request(), "one failure should not open circuit");
    breaker.record_failure();
    expect(!breaker.allow_request(), "threshold failures should open circuit");
    expect(breaker.state() == CircuitState::Open, "state should be open");

    std::this_thread::sleep_for(std::chrono::milliseconds(3));
    expect(breaker.allow_request(), "open circuit should allow half-open probe after cooldown");
    expect(breaker.state() == CircuitState::HalfOpen, "state should be half-open after cooldown");

    breaker.record_success();
    expect(breaker.state() == CircuitState::Closed, "success should close circuit");
    expect(breaker.failure_count() == 0, "success should reset failure count");
}
