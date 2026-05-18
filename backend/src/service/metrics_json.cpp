#include "service/metrics.h"
#include <nlohmann/json.hpp>
#include <string>

namespace monitor {

void to_json(nlohmann::json& j, const MemoryMetric& m) {
    j = nlohmann::json::object({
        {"total_kb",     m.total_kb},
        {"available_kb", m.available_kb},
        {"used_kb",      m.used_kb},
        {"used_percent", m.used_percent}
    });
}

void from_json(const nlohmann::json& j, MemoryMetric& m) {
    j.at("total_kb").get_to(m.total_kb);
    j.at("available_kb").get_to(m.available_kb);
    j.at("used_kb").get_to(m.used_kb);
    j.at("used_percent").get_to(m.used_percent);
}

void to_json(nlohmann::json& j, const CpuCoreMetric& m) {
    j = nlohmann::json::object({
        {"core_id",       m.core_id},
        {"usage_percent", m.usage_percent}
    });
}

void from_json(const nlohmann::json& j, CpuCoreMetric& m) {
    j.at("core_id").get_to(m.core_id);
    j.at("usage_percent").get_to(m.usage_percent);
}

void to_json(nlohmann::json& j, const ProcessMetric& m) {
    j = nlohmann::json::object({
        {"pid",                m.pid},
        {"name",               m.name},
        {"state",              std::string(1, m.state)},
        {"cpu_usage_percent",  m.cpu_usage_percent},
        {"memory_percent",     m.memory_percent},
        {"rss_kb",             m.rss_kb}
    });
}

void from_json(const nlohmann::json& j, ProcessMetric& m) {
    j.at("pid").get_to(m.pid);
    j.at("name").get_to(m.name);
    std::string state_str = j.at("state").get<std::string>();
    m.state = state_str.empty() ? '?' : state_str[0];
    j.at("cpu_usage_percent").get_to(m.cpu_usage_percent);
    j.at("memory_percent").get_to(m.memory_percent);
    j.at("rss_kb").get_to(m.rss_kb);
}

void to_json(nlohmann::json& j, const SystemMetrics& m) {
    j = nlohmann::json::object(); // создаём пустой объект
    j["cpu_usage_percent"] = m.cpu_usage_percent;
    j["load_avg_1"] = m.load_avg_1;
    j["load_avg_5"] = m.load_avg_5;
    j["load_avg_15"] = m.load_avg_15;
    j["uptime_sec"] = m.uptime_sec;

    nlohmann::json mem_json;
    monitor::to_json(mem_json, m.memory);
    j["memory"] = mem_json;

    nlohmann::json cores_json = nlohmann::json::array();
    for (const auto& core : m.cpu_cores) {
        nlohmann::json core_json;
        monitor::to_json(core_json, core);
        cores_json.push_back(core_json);
    }
    j["cpu_cores"] = cores_json;

    nlohmann::json processes_json = nlohmann::json::array();
    for (const auto& proc : m.processes) {
        nlohmann::json proc_json;
        monitor::to_json(proc_json, proc);
        processes_json.push_back(proc_json);
    }
    j["processes"] = processes_json;
}

void from_json(const nlohmann::json& j, SystemMetrics& m) {
    j.at("cpu_usage_percent").get_to(m.cpu_usage_percent);
    j.at("load_avg_1").get_to(m.load_avg_1);
    j.at("load_avg_5").get_to(m.load_avg_5);
    j.at("load_avg_15").get_to(m.load_avg_15);
    j.at("uptime_sec").get_to(m.uptime_sec);

    monitor::from_json(j.at("memory"), m.memory);

    m.cpu_cores.clear();
    for (const auto& core_json : j.at("cpu_cores")) {
        CpuCoreMetric core;
        monitor::from_json(core_json, core);
        m.cpu_cores.push_back(core);
    }

    m.processes.clear();
    for (const auto& proc_json : j.at("processes")) {
        ProcessMetric proc;
        monitor::from_json(proc_json, proc);
        m.processes.push_back(proc);
    }
}

} // namespace monitor