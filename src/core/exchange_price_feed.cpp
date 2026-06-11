#include "core/exchange_price_feed.hpp"

#include <curl/curl.h>

#include <cctype>
#include <cstdlib>
#include <map>
#include <stdexcept>
#include <string>
#include <utility>

namespace {

size_t write_callback(void* contents, size_t size, size_t nmemb, std::string* out)
{
    const size_t total_size = size * nmemb;
    out->append(static_cast<char*>(contents), total_size);
    return total_size;
}

std::string default_http_get(const std::string& url)
{
    CURL* curl = curl_easy_init();
    if (curl == nullptr) {
        throw std::runtime_error("Failed to initialize libcurl");
    }

    std::string read_buffer;
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &read_buffer);
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "stablecoin-depeg-monitor/1.0");
    curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT_MS, 5000L);

    const CURLcode res = curl_easy_perform(curl);
    long http_status = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_status);
    curl_easy_cleanup(curl);

    if (res != CURLE_OK) {
        throw std::runtime_error("Failed to fetch exchange data: " +
                                 std::string(curl_easy_strerror(res)));
    }
    if (http_status >= 400) {
        throw std::runtime_error("Exchange API returned HTTP status " +
                                 std::to_string(http_status));
    }
    return read_buffer;
}

double parse_json_number(const std::string& response, const std::string& field)
{
    const std::string key = "\"" + field + "\"";
    const std::size_t key_pos = response.find(key);
    if (key_pos == std::string::npos) {
        throw std::runtime_error("Exchange response did not contain field: " + field);
    }

    const std::size_t colon_pos = response.find(':', key_pos + key.size());
    if (colon_pos == std::string::npos) {
        throw std::runtime_error("Exchange response field was malformed: " + field);
    }

    std::size_t value_pos = colon_pos + 1;
    while (value_pos < response.size() &&
           std::isspace(static_cast<unsigned char>(response[value_pos]))) {
        ++value_pos;
    }
    if (value_pos < response.size() && response[value_pos] == '"') {
        ++value_pos;
    }

    char* end = nullptr;
    const char* start = response.c_str() + value_pos;
    const double value = std::strtod(start, &end);
    if (end == start) {
        throw std::runtime_error("Exchange response field was not numeric: " + field);
    }
    return value;
}

} // namespace

ExchangePriceFeed::ExchangePriceFeed()
    : ExchangePriceFeed(default_http_get)
{
}

ExchangePriceFeed::ExchangePriceFeed(HttpGet httpGet)
    : http_get_(std::move(httpGet))
{
    if (!http_get_) {
        throw std::invalid_argument("exchange HTTP getter is required");
    }
}

PricePoint ExchangePriceFeed::fetch_price(const std::string& stablecoin)
{
    const std::string pair = symbol_to_pair(stablecoin);
    const std::string url = "https://api.binance.com/api/v3/ticker/24hr?symbol=" + pair;
    const std::string response = http_get_(url);

    double price = parse_json_number(response, "lastPrice");
    if (should_invert_pair(stablecoin)) {
        if (price == 0.0) {
            throw std::runtime_error("Exchange price cannot be inverted when zero");
        }
        price = 1.0 / price;
    }

    const double volume = parse_json_number(response, "volume");
    const double quote_volume = parse_json_number(response, "quoteVolume");
    return PricePoint(price, volume, quote_volume);
}

std::string ExchangePriceFeed::symbol_to_pair(const std::string& symbol)
{
    static const std::map<std::string, std::string> pairs = {
        {"USDC", "USDCUSDT"},
        {"USDT", "USDCUSDT"},
        {"DAI", "DAIUSDT"},
        {"FDUSD", "FDUSDUSDT"},
        {"TUSD", "TUSDUSDT"}
    };

    const auto it = pairs.find(symbol);
    if (it == pairs.end()) {
        throw std::runtime_error(
            "exchange feed does not have a configured Binance pair for " + symbol +
            "; pass --coin=USDC, --coin=USDT, --coin=DAI, --coin=FDUSD, or --coin=TUSD");
    }
    return it->second;
}

bool ExchangePriceFeed::should_invert_pair(const std::string& symbol)
{
    return symbol == "USDT";
}
