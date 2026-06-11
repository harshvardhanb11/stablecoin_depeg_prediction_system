#pragma once

#include "core/idata_source.hpp"

#include <map>
#include <string>

class SamplePriceFeed : public IDataSource {
public:
    PricePoint fetch_price(const std::string& stablecoin) override;

private:
    static const std::map<std::string, PricePoint>& sample_prices();
};
