
#ifndef KVADRAOSDESKTOPTEAM2_METRICS_H
#define KVADRAOSDESKTOPTEAM2_METRICS_H

#include <cstdint>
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


};



#endif // KVADRAOSDESKTOPTEAM2_METRICS_H
