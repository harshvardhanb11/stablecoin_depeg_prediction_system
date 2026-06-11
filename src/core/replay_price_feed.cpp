#include "core/replay_price_feed.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace {

std::string trim(std::string value)
{
    const auto first = std::find_if_not(value.begin(), value.end(),
                                        [](unsigned char ch) { return std::isspace(ch); });
    const auto last = std::find_if_not(value.rbegin(), value.rend(),
                                       [](unsigned char ch) { return std::isspace(ch); }).base();
    if (first >= last) {
        return {};
    }
    return std::string(first, last);
}

std::vector<std::string> split_csv_line(const std::string& line)
{
    std::vector<std::string> fields;
    std::stringstream stream(line);
    std::string field;
    while (std::getline(stream, field, ',')) {
        fields.push_back(trim(field));
    }
    return fields;
}

bool is_header(const std::vector<std::string>& fields)
{
    return !fields.empty() && (fields[0] == "symbol" || fields[0] == "timestamp");
}

ReplayRecord parse_record(const std::vector<std::string>& fields,
                          const std::string& path,
                          int line_number)
{
    if (fields.size() != 4 && fields.size() != 5 && fields.size() != 6) {
        throw std::runtime_error(path + ":" + std::to_string(line_number) +
                                 ": expected symbol,price,volume,liquidity or "
                                 "timestamp,symbol,price,volume,liquidity[,expected_alert]");
    }

    const bool has_timestamp = fields.size() >= 5;
    const std::size_t symbol_index = has_timestamp ? 1 : 0;
    const std::size_t price_index = has_timestamp ? 2 : 1;

    ReplayRecord record;
    if (has_timestamp) {
        record.timestamp = fields[0];
        if (record.timestamp.empty()) {
            throw std::runtime_error(path + ":" + std::to_string(line_number) +
                                     ": timestamp is required");
        }
    }

    record.symbol = fields[symbol_index];
    if (record.symbol.empty()) {
        throw std::runtime_error(path + ":" + std::to_string(line_number) +
                                 ": symbol is required");
    }

    try {
        record.point = PricePoint(std::stod(fields[price_index]),
                                  std::stod(fields[price_index + 1]),
                                  std::stod(fields[price_index + 2]));
    } catch (const std::exception& ex) {
        throw std::runtime_error(path + ":" + std::to_string(line_number) +
                                 ": invalid numeric field: " + ex.what());
    }

    if (fields.size() == 6) {
        std::string label = fields[5];
        std::transform(label.begin(), label.end(), label.begin(),
                       [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
        record.has_expected_alert = true;
        if (label == "1" || label == "true" || label == "yes" ||
            label == "alert" || label == "depeg") {
            record.expected_alert = true;
        } else if (label == "0" || label == "false" || label == "no" ||
                   label == "normal" || label == "none") {
            record.expected_alert = false;
        } else {
            throw std::runtime_error(path + ":" + std::to_string(line_number) +
                                     ": expected_alert must be 0/1, true/false, or alert/normal");
        }
    }

    return record;
}

} // namespace

ReplayPriceFeed::ReplayPriceFeed(const std::string& path)
{
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("failed to open replay file: " + path);
    }

    std::string line;
    int line_number = 0;
    while (std::getline(input, line)) {
        ++line_number;
        line = trim(line);
        if (line.empty() || line[0] == '#') {
            continue;
        }

        const std::vector<std::string> fields = split_csv_line(line);
        if (is_header(fields)) {
            continue;
        }
        records_.push_back(parse_record(fields, path, line_number));
    }

    if (records_.empty()) {
        throw std::runtime_error("replay file contained no records: " + path);
    }
}

const std::vector<ReplayRecord>& ReplayPriceFeed::records() const
{
    return records_;
}
