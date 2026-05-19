
#ifndef KVADRAOSDESKTOPTEAM2_METRICS_H
#define KVADRAOSDESKTOPTEAM2_METRICS_H

#include <cstdint>
#include <iomanip>
#include <ios>
#include <iostream>
#include <string>
#include <vector>

namespace monitor {
    struct MemoryMetric {
        std::uint64_t total_kb{};
        std::uint64_t available_kb{};
        std::uint64_t used_kb{};
        double used_percent{};
    };

    struct CpuCoreMetric {
        int core_id{};
        double usage_percent{};
    };

    struct ProcessMetric {
        int pid{};
        std::string name;
        char state{'?'};
        double cpu_usage_percent{};
        double memory_percent{};
        std::uint64_t rss_kb{};
    };

    struct SystemMetrics {
        double cpu_usage_percent{};
        double load_avg_1{};
        double load_avg_5{};
        double load_avg_15{};
        std::uint64_t uptime_sec{};

        MemoryMetric memory{};

        std::vector<CpuCoreMetric> cpu_cores;
        std::vector<ProcessMetric> processes;

        void print(std::ostream& os = std::cout) const {
            os << std::fixed << std::setprecision(2);

            os << "==================== System Metrics ====================\n";
            os << "CPU Usage:       " << cpu_usage_percent << " %\n";
            os << "Load Average:    " << load_avg_1 << " (1m), "
               << load_avg_5 << " (5m), " << load_avg_15 << " (15m)\n";
            os << "Uptime:          " << uptime_sec << " sec\n\n";

            // --- Memory ---
            os << "Memory:\n";
            os << "  Total:         " << memory.total_kb << " KB\n";
            os << "  Used:          " << memory.used_kb << " KB\n";
            os << "  Available:     " << memory.available_kb << " KB\n";
            os << "  Usage:         " << memory.used_percent << " %\n\n";

            // --- CPU Cores ---
            os << "-------------------- CPU Cores (" << cpu_cores.size() << ") --------------------\n";
            if (cpu_cores.empty()) {
                os << "  No per-core data available.\n";
            } else {
                // Можно вывести в несколько колонок или простым списком
                os << "  Core ID   Usage (%)\n";
                for (const auto& core : cpu_cores) {
                    os << "  " << std::setw(4) << core.core_id
                       << "      " << std::setw(6) << core.usage_percent << " %\n";
                }
            }
            os << "\n";

            os << "------------------- Processes (" << processes.size() << ") -------------------\n";
            if (processes.empty()) {
                os << "  No process data available.\n";
            } else {
                os << "  " << std::left
                   << std::setw(7) << "PID"
                   << std::setw(25) << "Name"
                   << std::setw(10) << "CPU(%)"
                   << std::setw(10) << "MEM(%)"
                   << std::setw(12) << "RSS(KB)" << "\n";
                os << "  " << std::string(7+25+10+10+12 + 4, '-') << "\n";
                for (const auto& proc : processes) {
                    std::string name = proc.name;
                    if (name.size() > 24) name = name.substr(0, 21) + "...";
                    os << "  " << std::left
                       << std::setw(7) << proc.pid
                       << std::setw(25) << name
                       << std::setw(10) << proc.cpu_usage_percent
                       << std::setw(10) << proc.memory_percent
                       << std::setw(12) << proc.rss_kb << "\n";
                }
            }
            os << "========================================================\n";
        }
    };
}


#endif // KVADRAOSDESKTOPTEAM2_METRICS_H
