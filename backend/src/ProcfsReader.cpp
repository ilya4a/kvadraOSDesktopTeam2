
#include "../include/ProcfsReader.h"

#include <fstream>
#include <sstream>
#include <string>
#include <stdexcept>

ProcfsReader::CpuTimes ProcfsReader::read_cpu_times() {
    std::ifstream file("/proc/stat");
    if (!file) {
        throw std::runtime_error("Failed to open /proc/stat");
    }

    std::string cpu_label;
    std::uint64_t user = 0, nice = 0, system = 0, idle = 0, iowait = 0, irq = 0, softirq = 0, steal = 0;

    file >> cpu_label >> user >> nice >> system >> idle >> iowait >> irq >> softirq >> steal;
    if (cpu_label != "cpu") {
        throw std::runtime_error("Unexpected /proc/stat format");
    }

    CpuTimes times;
    times.idle = idle + iowait;
    times.total = user + nice + system + idle + iowait + irq + softirq + steal;
    return times;
}

MemoryMetric ProcfsReader::read_memory() {
    std::ifstream file("/proc/meminfo");
    if (!file) {
        throw std::runtime_error("Failed to open /proc/meminfo");
    }

    MemoryMetric mem{};
    std::uint64_t mem_total = 0;
    std::uint64_t mem_available = 0;

    std::string key;
    std::uint64_t value = 0;
    std::string unit;

    while (file >> key >> value >> unit) {
        if (key == "MemTotal:") {
            mem_total = value;
        } else if (key == "MemAvailable:") {
            mem_available = value;
        }
        if (mem_total && mem_available) {
            break;
        }
    }

    mem.total_kb = mem_total;
    mem.available_kb = mem_available;
    mem.used_kb = (mem_total >= mem_available) ? (mem_total - mem_available) : 0;
    mem.used_percent = (mem_total > 0) ? (static_cast<double>(mem.used_kb) * 100.0 / static_cast<double>(mem.total_kb)) : 0.0;
    return mem;
}


void ProcfsReader::read_loadavg(SystemMetrics& metrics) {
    std::ifstream file("/proc/loadavg");
    if (!file) {
        throw std::runtime_error("Failed to open /proc/loadavg");
    }

    file >> metrics.load_avg_1 >> metrics.load_avg_5 >> metrics.load_avg_15;
    //условное чсто задач за промежуток времени
}

void ProcfsReader::read_uptime(SystemMetrics& metrics) {
    std::ifstream file("/proc/uptime");
    if (!file) {
        throw std::runtime_error("Failed to open /proc/uptime");
    }

    double uptime_seconds = 0.0;
    file >> uptime_seconds;
    metrics.uptime_sec = static_cast<std::uint64_t>(uptime_seconds);
}

double ProcfsReader::calculate_cpu_usage(const CpuTimes& prev, const CpuTimes& cur) {
    const std::uint64_t total_diff = cur.total - prev.total;
    const std::uint64_t idle_diff = cur.idle - prev.idle;

    if (total_diff == 0) {
        return 0.0;
    }

    const std::uint64_t busy_diff = total_diff - idle_diff;
    return static_cast<double>(busy_diff) * 100.0 / static_cast<double>(total_diff);
}

SystemMetrics ProcfsReader::read_snapshot() {
    SystemMetrics metrics{};

    const CpuTimes current_cpu = read_cpu_times();
    if (has_prev_cpu_) {
        metrics.cpu_usage_percent = calculate_cpu_usage(prev_cpu_, current_cpu);
    } else {
        metrics.cpu_usage_percent = 0.0;
    }

    prev_cpu_ = current_cpu;
    has_prev_cpu_ = true;

    metrics.memory = read_memory();
    read_loadavg(metrics);
    read_uptime(metrics);

    return metrics;
}
