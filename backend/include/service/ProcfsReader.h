#ifndef KVADRAOSDESKTOPTEAM2_PROCFSREADER_H
#define KVADRAOSDESKTOPTEAM2_PROCFSREADER_H

#include <unordered_map>

#include "metrics.h"

using namespace monitor;

class ProcfsReader {
    bool sort_pc_;

  public:
    ProcfsReader(bool sort_pc = false);
    SystemMetrics read_snapshot();

  private:
    struct CpuTimes {
        std::uint64_t idle {};
        std::uint64_t total {};
    };

    struct CpuSnapshot {
        CpuTimes total;
        std::vector<std::pair<int, CpuTimes>> cores;
    };

    struct ProcessRaw {
        std::uint64_t cpu_ticks {};
        std::string name;
        char state { '?' };
        std::uint64_t rss_kb {};
    };

    CpuSnapshot read_cpu_snapshot() const;
    MemoryMetric read_memory() const;
    void read_loadavg(SystemMetrics &metrics) const;
    void read_uptime(SystemMetrics &metrics) const;

    std::vector<ProcessMetric> read_processes(const MemoryMetric &memory, std::uint64_t total_cpu_diff);

    static double calculate_cpu_usage(const CpuTimes &prev, const CpuTimes &cur);
    static bool is_numeric_name(const std::string &s);
    static ProcessRaw read_process_raw(int pid);

    CpuTimes prev_cpu_ {};
    bool has_prev_cpu_ { false };

    std::unordered_map<int, CpuTimes> prev_cpu_cores_;
    std::unordered_map<int, std::uint64_t> prev_process_ticks_;
};

#endif // KVADRAOSDESKTOPTEAM2_PROCFSREADER_H
