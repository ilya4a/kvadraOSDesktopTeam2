
#ifndef KVADRAOSDESKTOPTEAM2_METRICS_H
#define KVADRAOSDESKTOPTEAM2_METRICS_H

#include <cstdint>
#include <iomanip>
#include <ios>
#include <iostream>
#include <string>

struct CpuCoreMetric {
    int core_id{};
    double usage_percent{};
};

struct MemoryMetric {
    std::uint64_t total_kb{};
    std::uint64_t available_kb{};
    std::uint64_t used_kb{};
    double used_percent{};
};

struct ProcessMetric {
    int pid{};
    std::string name;
    double cpu_percent{};
    double memory_percent{};
    long rss_kb{};
};

// struct SystemMetrics {
//     double load_avg_1{};
//     double load_avg_5{};
//     double load_avg_15{};
//     std::uint64_t uptime_sec{};
//     std::vector<CpuCoreMetric> cpu_cores;
//     MemoryMetric memory;
//     std::vector<ProcessMetric> processes;
// };

struct SystemMetrics {
    double cpu_usage_percent{};
    double load_avg_1{};
    double load_avg_5{};
    double load_avg_15{};
    std::uint64_t uptime_sec{};
    MemoryMetric memory{};

    void print(std::ostream& os = std::cout) const {
        os << std::fixed << std::setprecision(2);

        os << "System Metrics\n";

        os << "CPU Usage: " << cpu_usage_percent << " %\n";

        os << "Load Average: "
           << load_avg_1 << " (1m), "
           << load_avg_5 << " (5m), "
           << load_avg_15 << " (15m)\n";

        os << "Uptime: " << uptime_sec << " sec\n";

        os << "Memory:\n";
        os << "  Total:     " << memory.total_kb << " KB\n";
        os << "  Used:      " << memory.used_kb << " KB\n";
        os << "  Available: " << memory.available_kb << " KB\n";
        os << "  Usage:     " << memory.used_percent << " %\n";
        os << "==========================\n";
    }
};



#endif // KVADRAOSDESKTOPTEAM2_METRICS_H
