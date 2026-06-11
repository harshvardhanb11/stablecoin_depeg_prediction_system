#include "util/statistics.hpp"

#include <cmath>
#include <numeric>
#include <stdexcept>

double Statistics::mean(const std::vector<double>& values)
{
    if (values.empty()) {
        throw std::invalid_argument("mean requires at least one value");
    }

    const double total = std::accumulate(values.begin(), values.end(), 0.0);
    return total / static_cast<double>(values.size());
}

double Statistics::variance(const std::vector<double>& values)
{
    if (values.size() < 2) {
        return 0.0;
    }

    const double avg = mean(values);
    double sum_squared_error = 0.0;
    for (double value : values) {
        const double delta = value - avg;
        sum_squared_error += delta * delta;
    }

    return sum_squared_error / static_cast<double>(values.size());
}

double Statistics::standard_deviation(const std::vector<double>& values)
{
    return std::sqrt(variance(values));
}
