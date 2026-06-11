#pragma once
#include "core/idata_source.hpp"
#include <map>

class CoinGeckoPriceFeed : public IDataSource {
public:
    PricePoint fetch_price(const std::string& stablecoin) override;

private:
    std::string symbol_to_id(const std::string& symbol);
};
