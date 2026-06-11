#include "util/statistics.hpp"

#include <cmath>
#include <stdexcept>

namespace {

void expect(bool condition, const char* message)
{
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void expect_near(double actual, double expected, double tolerance, const char* message)
{
    if (std::abs(actual - expected) > tolerance) {
        throw std::runtime_error(message);
    }
}

} // namespace

void run_statistics_tests()
{
    expect_near(Statistics::mean({1.0, 2.0, 3.0}), 2.0, 0.00000001,
                "mean calculation failed");
    expect_near(Statistics::standard_deviation({1.0, 2.0, 3.0}), 0.81649658,
                0.00000001, "standard deviation calculation failed");

    bool threw = false;
    try {
        (void)Statistics::mean({});
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    expect(threw, "empty mean should throw invalid_argument");
}
