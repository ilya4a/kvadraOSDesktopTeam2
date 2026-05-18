
#ifndef KVADRAOSDESKTOPTEAM2_METRICS_JSON_H
#define KVADRAOSDESKTOPTEAM2_METRICS_JSON_H

#include <nlohmann/json.hpp>
#include "metrics.h"

namespace monitor {

    void to_json(nlohmann::json& j, const MemoryMetric& m);
    void from_json(const nlohmann::json& j, MemoryMetric& m);

    void to_json(nlohmann::json& j, const CpuCoreMetric& m);
    void from_json(const nlohmann::json& j, CpuCoreMetric& m);

    void to_json(nlohmann::json& j, const ProcessMetric& m);
    void from_json(const nlohmann::json& j, ProcessMetric& m);

    void to_json(nlohmann::json& j, const SystemMetrics& m);
    void from_json(const nlohmann::json& j, SystemMetrics& m);

} // namespace monitor


#endif // KVADRAOSDESKTOPTEAM2_METRICS_JSON_H
