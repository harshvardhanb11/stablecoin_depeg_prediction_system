#include "core/exchange_price_feed.hpp"

#include <cmath>
#include <stdexcept>
#include <string>

namespace {

void expect(bool condition, const char* message)
{
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void expect_close(double actual, double expected, double tolerance, const char* message)
{
    if (std::fabs(actual - expected) > tolerance) {
        throw std::runtime_error(message);
    }
}

} // namespace

void run_exchange_price_feed_tests()
{
    std::string requested_url;
    ExchangePriceFeed feed([&requested_url](const std::string& url) {
        requested_url = url;
        return R"({"symbol":"USDCUSDT","lastPrice":"0.99970000","volume":"123456.5","quoteVolume":"123419.0"})";
    });

    const PricePoint usdc = feed.fetch_price("USDC");
    expect(requested_url.find("symbol=USDCUSDT") != std::string::npos,
           "exchange feed should request the configured exchange pair");
    expect_close(usdc.price, 0.9997, 0.000001,
                 "exchange feed should parse lastPrice");
    expect_close(usdc.volume, 123456.5, 0.000001,
                 "exchange feed should parse base volume");
    expect_close(usdc.liquidity, 123419.0, 0.000001,
                 "exchange feed should parse quote volume as liquidity");

    ExchangePriceFeed inverted([](const std::string&) {
        return R"({"symbol":"USDCUSDT","lastPrice":"0.99800000","volume":"1000","quoteVolume":"998"})";
    });
    const PricePoint usdt = inverted.fetch_price("USDT");
    expect_close(usdt.price, 1.002004, 0.000001,
                 "exchange feed should invert USDCUSDT for USDT");

    bool rejected = false;
    try {
        (void)feed.fetch_price("FRAX");
    } catch (const std::runtime_error&) {
        rejected = true;
    }
    expect(rejected, "exchange feed should reject unsupported exchange pairs clearly");
}
