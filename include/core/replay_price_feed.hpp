#pragma once

#include "util/price_point.hpp"

#include <string>
#include <vector>

struct ReplayRecord {
    std::string timestamp;
    std::string symbol;
    PricePoint point;
    bool has_expected_alert = false;
    bool expected_alert = false;
};

class ReplayPriceFeed {
public:
    explicit ReplayPriceFeed(const std::string& path);

    const std::vector<ReplayRecord>& records() const;

private:
    std::vector<ReplayRecord> records_;
};
