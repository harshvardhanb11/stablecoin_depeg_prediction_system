#pragma once
#include <string>
#include "util/price_point.hpp"

class IDataSource {
public:
    virtual ~IDataSource() = default;
    virtual PricePoint fetch_price(const std::string& stablecoin) = 0;
};
