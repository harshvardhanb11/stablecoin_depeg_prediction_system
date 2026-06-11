#include "core/performance_monitor.hpp"

#include <iomanip>
#include <sstream>

PerformanceMonitor::PerformanceMonitor()
    : started_at_(std::chrono::steady_clock::now())
{
}

void PerformanceMonitor::record_processed_point()
{
    ++processed_points_;
}

void PerformanceMonitor::record_alert()
{
    ++alerts_sent_;
}

std::string PerformanceMonitor::summary() const
{
    const auto elapsed = std::chrono::steady_clock::now() - started_at_;
    const double seconds =
        std::chrono::duration_cast<std::chrono::duration<double>>(elapsed).count();
    const double rate = seconds > 0.0
        ? static_cast<double>(processed_points_) / seconds
        : 0.0;

    std::ostringstream out;
    out << std::fixed << std::setprecision(2)
        << "processed_points=" << processed_points_
        << " alerts=" << alerts_sent_
        << " runtime_seconds=" << seconds
        << " points_per_second=" << rate;
    return out.str();
}
