#include "app/tracker_app.hpp"
#include "util/config.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void print_usage(const char* program)
{
    std::cout
        << "Usage: " << program << " [options]\n"
        << "\nOptions:\n"
        << "  --threshold=<value>   Alert threshold from 0.0 to 1.0. Default: "
        << Config::DEFAULT_THRESHOLD << "\n"
        << "  --coin=<symbol>       Add a stablecoin symbol. Can be repeated.\n"
        << "                       Default: USDC, USDT, DAI, FRAX, BUSD.\n"
        << "                       With --exchange: USDC, USDT, DAI.\n"
        << "  --sample             Use built-in sample prices instead of CoinGecko.\n"
        << "  --exchange           Use Binance exchange ticker data instead of CoinGecko.\n"
        << "  --replay=<csv>       Replay rows as timestamp,symbol,price,volume,liquidity.\n"
        << "  --tui                Print compact monitoring table for latest snapshots.\n"
        << "  --iterations=<n>     Number of latest snapshots to fetch. Default: 1.\n"
        << "  --interval-ms=<n>    Delay between latest snapshots. Default: 1000.\n"
        << "  --help               Show this message.\n";
}

bool starts_with(const std::string& value, const std::string& prefix)
{
    return value.rfind(prefix, 0) == 0;
}

double parse_threshold(const std::string& value)
{
    char* end = nullptr;
    const double threshold = std::strtod(value.c_str(), &end);
    if (end == value.c_str() || *end != '\0' || threshold < 0.0 || threshold > 1.0) {
        throw std::invalid_argument("threshold must be a number between 0.0 and 1.0");
    }
    return threshold;
}

int parse_non_negative_int(const std::string& value, const std::string& option)
{
    char* end = nullptr;
    const long parsed = std::strtol(value.c_str(), &end, 10);
    if (end == value.c_str() || *end != '\0' || parsed < 0) {
        throw std::invalid_argument(option + " must be a non-negative integer");
    }
    return static_cast<int>(parsed);
}

int parse_positive_int(const std::string& value, const std::string& option)
{
    const int parsed = parse_non_negative_int(value, option);
    if (parsed < 1) {
        throw std::invalid_argument(option + " must be at least 1");
    }
    return parsed;
}

std::string normalize_symbol(std::string symbol)
{
    std::transform(symbol.begin(), symbol.end(), symbol.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::toupper(ch)); });
    return symbol;
}

} // namespace

int main(int argc, char* argv[])
{
    double threshold = Config::DEFAULT_THRESHOLD;
    std::vector<std::string> symbols;
    DataSourceKind data_source = DataSourceKind::CoinGecko;
    std::string replay_file;
    bool compact_tui = false;
    int iterations = 1;
    int interval_ms = 1000;

    try {
        for (int i = 1; i < argc; ++i) {
            const std::string arg = argv[i];

            if (arg == "--help" || arg == "-h") {
                print_usage(argv[0]);
                return 0;
            }

            if (starts_with(arg, "--threshold=")) {
                threshold = parse_threshold(arg.substr(std::string("--threshold=").size()));
                continue;
            }

            if (starts_with(arg, "--coin=")) {
                std::string symbol = arg.substr(std::string("--coin=").size());
                if (symbol.empty()) {
                    throw std::invalid_argument("--coin requires a non-empty symbol");
                }
                symbols.push_back(normalize_symbol(symbol));
                continue;
            }

            if (arg == "--sample") {
                data_source = DataSourceKind::Sample;
                continue;
            }

            if (arg == "--exchange") {
                data_source = DataSourceKind::Exchange;
                continue;
            }

            if (starts_with(arg, "--replay=")) {
                replay_file = arg.substr(std::string("--replay=").size());
                if (replay_file.empty()) {
                    throw std::invalid_argument("--replay requires a non-empty file path");
                }
                continue;
            }

            if (arg == "--tui") {
                compact_tui = true;
                continue;
            }

            if (starts_with(arg, "--iterations=")) {
                iterations = parse_positive_int(
                    arg.substr(std::string("--iterations=").size()), "--iterations");
                continue;
            }

            if (starts_with(arg, "--interval-ms=")) {
                interval_ms = parse_non_negative_int(
                    arg.substr(std::string("--interval-ms=").size()), "--interval-ms");
                continue;
            }

            throw std::invalid_argument("unknown argument: " + arg);
        }

    } catch (const std::invalid_argument& ex) {
        std::cerr << "Error: " << ex.what() << "\n\n";
        print_usage(argv[0]);
        return 1;
    }

    try {
        TrackerApp app(threshold, symbols, data_source, replay_file, compact_tui,
                       iterations, interval_ms);
        app.run();
        app.print_stats();
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << '\n';
        return 1;
    }

    return 0;
}
