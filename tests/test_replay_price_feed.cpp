#include "core/replay_price_feed.hpp"

#include <fstream>
#include <stdexcept>
#include <string>

namespace {

void expect(bool condition, const char* message)
{
    if (!condition) {
        throw std::runtime_error(message);
    }
}

} // namespace

void run_replay_price_feed_tests()
{
    const std::string path = "/tmp/stablecoin_replay_test.csv";
    {
        std::ofstream out(path);
        out << "timestamp,symbol,price,volume,liquidity,expected_alert\n";
        out << "2026-01-01T00:00:00Z,USDC,1.0000,1000000,5.0,normal\n";
        out << "2026-01-01T00:00:01Z,USDC,0.9825,4500000,0.7,alert\n";
        out << "2026-01-01T00:00:02Z,DAI,1.0010,900000,4.5,0\n";
    }

    ReplayPriceFeed feed(path);
    expect(feed.records().size() == 3, "replay feed should parse all records");
    expect(feed.records()[1].symbol == "USDC", "replay feed should preserve symbol");
    expect(feed.records()[1].timestamp == "2026-01-01T00:00:01Z",
           "replay feed should preserve timestamps");
    expect(feed.records()[1].has_expected_alert,
           "replay feed should mark labeled rows");
    expect(feed.records()[1].expected_alert,
           "replay feed should parse alert labels");
    expect(feed.records()[1].point.price < 0.99, "replay feed should parse stressed price");
    expect(feed.records()[2].point.volume == 900000.0, "replay feed should parse volume");

    const std::string legacy_path = "/tmp/stablecoin_replay_legacy_test.csv";
    {
        std::ofstream out(legacy_path);
        out << "symbol,price,volume,liquidity\n";
        out << "FRAX,0.9810,800000,0.6\n";
    }
    ReplayPriceFeed legacy_feed(legacy_path);
    expect(legacy_feed.records().size() == 1, "replay feed should keep legacy CSV support");
    expect(legacy_feed.records()[0].timestamp.empty(),
           "legacy replay rows should not invent timestamps");
    expect(!legacy_feed.records()[0].has_expected_alert,
           "legacy replay rows should not invent labels");
}
