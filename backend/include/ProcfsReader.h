#ifndef KVADRAOSDESKTOPTEAM2_PROCFSREADER_H
#define KVADRAOSDESKTOPTEAM2_PROCFSREADER_H

#include "metrics.h"


class ProcfsReader {
public:
    SystemMetrics read_snapshot();

private:
    struct CpuTimes {
        std::uint64_t idle{};
        std::uint64_t total{};
    };

    CpuTimes prev_cpu_{};
    bool has_prev_cpu_{false};

    static CpuTimes read_cpu_times();
    static MemoryMetric read_memory();

    static void read_loadavg(SystemMetrics& metrics);
    static void read_uptime(SystemMetrics& metrics);

    static double calculate_cpu_usage(const CpuTimes& prev, const CpuTimes& cur);
};

#endif // KVADRAOSDESKTOPTEAM2_PROCFSREADER_H
