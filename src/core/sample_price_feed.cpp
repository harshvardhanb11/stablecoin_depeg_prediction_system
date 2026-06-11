#include "core/sample_price_feed.hpp"

#include <stdexcept>

PricePoint SamplePriceFeed::fetch_price(const std::string& stablecoin)
{
    const auto& prices = sample_prices();
    const auto found = prices.find(stablecoin);
    if (found == prices.end()) {
        throw std::invalid_argument("no sample price configured for " + stablecoin);
    }

    return found->second;
}

const std::map<std::string, PricePoint>& SamplePriceFeed::sample_prices()
{
    static const std::map<std::string, PricePoint> prices = {
        {"USDC", PricePoint(1.0001, 1200000.0, 8.0)},
        {"USDT", PricePoint(0.9997, 1800000.0, 7.0)},
        {"DAI", PricePoint(1.0012, 850000.0, 4.5)},
        {"FRAX", PricePoint(0.9925, 240000.0, 1.2)},
        {"BUSD", PricePoint(1.0000, 100000.0, 2.0)}
    };

    return prices;
}
