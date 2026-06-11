#include "core/data_ingestion.hpp"

#include <stdexcept>
#include <utility>

DataIngestion::DataIngestion(std::unique_ptr<IDataSource> source)
    : source_(std::move(source))
{
    if (!source_) {
        throw std::invalid_argument("data source is required");
    }
}

std::map<std::string, PricePoint> DataIngestion::fetch_latest(
    const std::vector<std::string>& symbols)
{
    std::map<std::string, PricePoint> latest;
    for (const auto& symbol : symbols) {
        latest.emplace(symbol, source_->fetch_price(symbol));
    }
    return latest;
}
