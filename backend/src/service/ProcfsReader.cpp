#include "service/ProcfsReader.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unistd.h>

namespace fs = std::filesystem;


bool ProcfsReader::is_numeric_name(const std::string& s) {
    return !s.empty() &&
           std::all_of(s.begin(), s.end(), [](unsigned char c) { return std::isdigit(c) != 0; });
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


ProcfsReader::CpuSnapshot ProcfsReader::read_cpu_snapshot() const {
    std::ifstream file("/proc/stat");

    if (!file) {
        throw std::runtime_error("Failed to open /proc/stat");
    }

    CpuSnapshot snapshot{};
    std::string line;

    while (std::getline(file, line)) {
        if (line.rfind("cpu", 0) != 0) {
            break;
        }

        std::istringstream iss(line);
        std::string label;
        std::uint64_t user = 0, nice = 0, system = 0, idle = 0;
        std::uint64_t iowait = 0, irq = 0, softirq = 0, steal = 0;

        iss >> label >> user >> nice >> system >> idle >> iowait >> irq >> softirq >> steal;

        CpuTimes times{};
        times.idle = idle + iowait;
        times.total = user + nice + system + idle + iowait + irq + softirq + steal;

        if (label == "cpu") {
            snapshot.total = times;
        } else if (label.size() > 3 && label.rfind("cpu", 0) == 0 &&
                   std::all_of(label.begin() + 3, label.end(),
                               [](unsigned char c) { return std::isdigit(c) != 0; })) {
            const int core_id = std::stoi(label.substr(3));
            snapshot.cores.emplace_back(core_id, times);
        }
    }

    return snapshot;
}

MemoryMetric ProcfsReader::read_memory() const {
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
    mem.used_percent = (mem_total > 0)
        ? (static_cast<double>(mem.used_kb) * 100.0 / static_cast<double>(mem.total_kb))
        : 0.0;

    return mem;
}


void ProcfsReader::read_loadavg(SystemMetrics& metrics) const {
    std::ifstream file("/proc/loadavg");
    if (!file) {
        throw std::runtime_error("Failed to open /proc/loadavg");
    }

    file >> metrics.load_avg_1 >> metrics.load_avg_5 >> metrics.load_avg_15;
}

void ProcfsReader::read_uptime(SystemMetrics& metrics) const {
    std::ifstream file("/proc/uptime");
    if (!file) {
        throw std::runtime_error("Failed to open /proc/uptime");
    }

    double uptime_seconds = 0.0;
    file >> uptime_seconds;
    metrics.uptime_sec = static_cast<std::uint64_t>(uptime_seconds);
}

ProcfsReader::ProcessRaw ProcfsReader::read_process_raw(int pid) {
    ProcessRaw raw{};

    {
        std::ifstream comm("/proc/" + std::to_string(pid) + "/comm");
        if (comm) {
            std::getline(comm, raw.name);
        }
    }

    std::ifstream stat("/proc/" + std::to_string(pid) + "/stat");
    if (!stat) {
        throw std::runtime_error("Failed to open /proc/<pid>/stat");
    }

    std::string line;
    std::getline(stat, line);

    const auto rparen = line.rfind(')');

    if (rparen == std::string::npos || rparen + 2 >= line.size()) {
        throw std::runtime_error("Unexpected /proc/<pid>/stat format");
    }

    std::istringstream iss(line.substr(rparen + 2));

    char state{};
    iss >> state;
    raw.state = state;

    std::uint64_t dummy{};
    for (int i = 0; i < 10; ++i) iss >> dummy;

    std::uint64_t utime = 0;
    std::uint64_t stime = 0;
    iss >> utime >> stime;

    for (int i = 0; i < 8; ++i) iss >> dummy;

    long rss_pages = 0;
    iss >> rss_pages;

    raw.cpu_ticks = utime + stime;

    const long page_size = sysconf(_SC_PAGESIZE);
    if (rss_pages > 0 && page_size > 0) {
        raw.rss_kb = static_cast<std::uint64_t>(rss_pages) *
                     static_cast<std::uint64_t>(page_size) / 1024ULL;
    } else {
        raw.rss_kb = 0;
    }

    return raw;
}

std::vector<ProcessMetric> ProcfsReader::read_processes(const MemoryMetric& memory,
                                                        std::uint64_t total_cpu_diff) {
    std::vector<ProcessMetric> result;
    std::unordered_map<int, std::uint64_t> new_process_ticks;
    result.reserve(256);

    for (const auto& entry : fs::directory_iterator("/proc")) {
        if (!entry.is_directory()) {
            continue;
        }

        const std::string pid_str = entry.path().filename().string();
        if (!is_numeric_name(pid_str)) {
            continue;
        }

        const int pid = std::stoi(pid_str);

        try {
            const ProcessRaw raw = read_process_raw(pid);

            double cpu_percent = 0.0;
            const auto prev_it = prev_process_ticks_.find(pid);
            if (total_cpu_diff > 0 && prev_it != prev_process_ticks_.end() &&
                raw.cpu_ticks >= prev_it->second) {
                cpu_percent = static_cast<double>(raw.cpu_ticks - prev_it->second) * 100.0 /
                              static_cast<double>(total_cpu_diff);
            }

            ProcessMetric metric{};
            metric.pid = pid;
            metric.name = raw.name;
            metric.state = raw.state;
            metric.cpu_usage_percent = cpu_percent;
            metric.rss_kb = raw.rss_kb;
            metric.memory_percent = (memory.total_kb > 0)
                ? (static_cast<double>(raw.rss_kb) * 100.0 / static_cast<double>(memory.total_kb))
                : 0.0;

            result.push_back(std::move(metric));
            new_process_ticks[pid] = raw.cpu_ticks;
        } catch (...) {
            continue;
        }
    }

    prev_process_ticks_.swap(new_process_ticks);

    std::sort(result.begin(), result.end(),
              [](const ProcessMetric& a, const ProcessMetric& b) {
                  return a.cpu_usage_percent > b.cpu_usage_percent;
              });

    return result;
}

ProcfsReader::ProcfsReader(bool sort_pc): sort_pc_(sort_pc) {}

SystemMetrics ProcfsReader::read_snapshot() {
    SystemMetrics metrics{};

    const CpuSnapshot cpu_snapshot = read_cpu_snapshot();
    const MemoryMetric memory = read_memory();

    metrics.memory = memory;
    read_loadavg(metrics);
    read_uptime(metrics);

    const std::uint64_t total_cpu_diff = has_prev_cpu_
        ? (cpu_snapshot.total.total - prev_cpu_.total)
        : 0;

    if (has_prev_cpu_) {
        metrics.cpu_usage_percent = calculate_cpu_usage(prev_cpu_, cpu_snapshot.total);
    } else {
        metrics.cpu_usage_percent = 0.0;
    }

    metrics.cpu_cores.reserve(cpu_snapshot.cores.size());
    for (const auto& [core_id, cur_times] : cpu_snapshot.cores) {
        double usage = 0.0;
        const auto it = prev_cpu_cores_.find(core_id);
        if (it != prev_cpu_cores_.end()) {
            usage = calculate_cpu_usage(it->second, cur_times);
        }

        metrics.cpu_cores.push_back(CpuCoreMetric{core_id, usage});
        prev_cpu_cores_[core_id] = cur_times;
    }

    if (sort_pc_) {
        std::sort(metrics.cpu_cores.begin(), metrics.cpu_cores.end(),
                  [](const CpuCoreMetric& a, const CpuCoreMetric& b) {
                      return a.core_id < b.core_id;
                  });
    }

    metrics.processes = read_processes(memory, total_cpu_diff);

    prev_cpu_ = cpu_snapshot.total;
    has_prev_cpu_ = true;

    return metrics;
}