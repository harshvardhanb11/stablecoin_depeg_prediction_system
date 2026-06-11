#pragma once

#include "core/idata_source.hpp"

#include <map>
#include <memory>
#include <string>
#include <vector>

class DataIngestion {
public:
    explicit DataIngestion(std::unique_ptr<IDataSource> source);

    std::map<std::string, PricePoint> fetch_latest(
        const std::vector<std::string>& symbols);

private:
    std::unique_ptr<IDataSource> source_;
};
