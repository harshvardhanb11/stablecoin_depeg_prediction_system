#pragma once

#include <chrono>
#include <cstddef>
#include <string>

class PerformanceMonitor {
public:
    PerformanceMonitor();

    void record_processed_point();
    void record_alert();
    std::string summary() const;

private:
    std::chrono::steady_clock::time_point started_at_;
    std::size_t processed_points_ = 0;
    std::size_t alerts_sent_ = 0;
};
