#include "core/coingecko_price_feed.hpp"

#include <cstdlib>
#include <curl/curl.h>
#include <cctype>
#include <sstream>
#include <stdexcept>

namespace {

size_t write_callback(void* contents, size_t size, size_t nmemb, std::string* out)
{
    const size_t total_size = size * nmemb;
    out->append(static_cast<char*>(contents), total_size);
    return total_size;
}

double parse_usd_price(const std::string& response)
{
    const std::string key = "\"usd\"";
    const std::size_t key_pos = response.find(key);
    if (key_pos == std::string::npos) {
        throw std::runtime_error("CoinGecko response did not contain a USD price");
    }

    const std::size_t colon_pos = response.find(':', key_pos + key.size());
    if (colon_pos == std::string::npos) {
        throw std::runtime_error("CoinGecko USD price was malformed");
    }

    std::size_t value_pos = colon_pos + 1;
    while (value_pos < response.size() &&
           std::isspace(static_cast<unsigned char>(response[value_pos]))) {
        ++value_pos;
    }

    char* end = nullptr;
    const char* start = response.c_str() + value_pos;
    const double price = std::strtod(start, &end);
    if (end == start) {
        throw std::runtime_error("CoinGecko USD price was not numeric");
    }

    return price;
}

}

PricePoint CoinGeckoPriceFeed::fetch_price(const std::string& stablecoin) {
    std::string coin_id = symbol_to_id(stablecoin);
    std::string url = "https://api.coingecko.com/api/v3/simple/price?ids=" + coin_id + "&vs_currencies=usd";

    CURL* curl = curl_easy_init();
    if (!curl) {
        throw std::runtime_error("Failed to initialize libcurl");
    }

    std::string read_buffer;

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &read_buffer);
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "stablecoin-depeg-monitor/1.0");
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L);

    const CURLcode res = curl_easy_perform(curl);
    long http_status = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_status);
    curl_easy_cleanup(curl);

    if (res != CURLE_OK) {
        throw std::runtime_error("Failed to fetch data from CoinGecko: " +
                                 std::string(curl_easy_strerror(res)));
    }
    if (http_status >= 400) {
        throw std::runtime_error("CoinGecko returned HTTP status " +
                                 std::to_string(http_status));
    }

    double price = parse_usd_price(read_buffer);
    return PricePoint(price, 0.0, 1.0);
}

std::string CoinGeckoPriceFeed::symbol_to_id(const std::string& symbol) {
    static std::map<std::string, std::string> map = {
        {"USDC", "usd-coin"}, {"USDT", "tether"}, {"DAI", "dai"},
        {"FRAX", "frax"}, {"BUSD", "binance-usd"}
    };
    return map.count(symbol) ? map[symbol] : symbol;
}
