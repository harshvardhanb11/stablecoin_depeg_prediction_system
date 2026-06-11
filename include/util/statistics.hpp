#pragma once

#include <vector>

class Statistics {
public:
    static double mean(const std::vector<double>& values);
    static double variance(const std::vector<double>& values);
    static double standard_deviation(const std::vector<double>& values);
};
