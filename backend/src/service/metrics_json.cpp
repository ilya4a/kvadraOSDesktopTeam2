#include "service/metrics.h"
#include <nlohmann/json.hpp>

namespace monitor {

    void to_json(nlohmann::json &j, const MemoryMetric &m) {
        j = nlohmann::json {
            { "total_kb",     m.total_kb     },
            { "available_kb", m.available_kb },
            { "used_kb",      m.used_kb      },
            { "used_percent", m.used_percent }
        };
    }

    void from_json(const nlohmann::json &j, MemoryMetric &m) {
        j.at("total_kb").get_to(m.total_kb);
        j.at("available_kb").get_to(m.available_kb);
        j.at("used_kb").get_to(m.used_kb);
        j.at("used_percent").get_to(m.used_percent);
    }

    void to_json(nlohmann::json &j, const CpuCoreMetric &m) {
        j = nlohmann::json {
            { "core_id",       m.core_id       },
            { "usage_percent", m.usage_percent }
        };
    }

    void from_json(const nlohmann::json &j, CpuCoreMetric &m) {
        j.at("core_id").get_to(m.core_id);
        j.at("usage_percent").get_to(m.usage_percent);
    }

    void to_json(nlohmann::json &j, const ProcessMetric &m) {
        j = nlohmann::json {
            { "pid", m.pid },
            { "name", m.name },
            { "state", std::string(1, m.state) },
            { "cpu_usage_percent", m.cpu_usage_percent },
            { "memory_percent", m.memory_percent },
            { "rss_kb", m.rss_kb }
        };
    }

    void from_json(const nlohmann::json &j, ProcessMetric &m) {
        j.at("pid").get_to(m.pid);
        j.at("name").get_to(m.name);

        const std::string state_str = j.at("state").get<std::string>();
        m.state = state_str.empty() ? '?' : state_str[0];

        j.at("cpu_usage_percent").get_to(m.cpu_usage_percent);
        j.at("memory_percent").get_to(m.memory_percent);
        j.at("rss_kb").get_to(m.rss_kb);
    }

    void to_json(nlohmann::json &j, const SystemMetrics &m) {
        j = nlohmann::json {
            { "cpu_usage_percent", m.cpu_usage_percent },
            { "load_avg_1",        m.load_avg_1        },
            { "load_avg_5",        m.load_avg_5        },
            { "load_avg_15",       m.load_avg_15       },
            { "uptime_sec",        m.uptime_sec        },
            { "memory",            m.memory            },
            { "cpu_cores",         m.cpu_cores         },
            { "processes",         m.processes         }
        };
    }

    void from_json(const nlohmann::json &j, SystemMetrics &m) {
        j.at("cpu_usage_percent").get_to(m.cpu_usage_percent);
        j.at("load_avg_1").get_to(m.load_avg_1);
        j.at("load_avg_5").get_to(m.load_avg_5);
        j.at("load_avg_15").get_to(m.load_avg_15);
        j.at("uptime_sec").get_to(m.uptime_sec);
        j.at("memory").get_to(m.memory);
        j.at("cpu_cores").get_to(m.cpu_cores);
        j.at("processes").get_to(m.processes);
    }

} // namespace monitor
