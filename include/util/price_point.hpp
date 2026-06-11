#pragma once
#include <chrono>

struct PricePoint {
    std::chrono::system_clock::time_point timestamp;
    double price;
    double volume;
    double liquidity;

    PricePoint(double p = 1.0, double v = 0.0, double l = 0.0)
        : timestamp(std::chrono::system_clock::now()), price(p), volume(v), liquidity(l) {}
};
