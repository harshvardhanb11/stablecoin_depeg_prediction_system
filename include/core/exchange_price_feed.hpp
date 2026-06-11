#pragma once

#include "core/idata_source.hpp"

#include <functional>
#include <string>

class ExchangePriceFeed : public IDataSource {
public:
    using HttpGet = std::function<std::string(const std::string& url)>;

    ExchangePriceFeed();
    explicit ExchangePriceFeed(HttpGet httpGet);

    PricePoint fetch_price(const std::string& stablecoin) override;

private:
    HttpGet http_get_;

    static std::string symbol_to_pair(const std::string& symbol);
    static bool should_invert_pair(const std::string& symbol);
};
