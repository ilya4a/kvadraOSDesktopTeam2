
#ifndef KVADRAOSDESKTOPTEAM2_METRICSCOLLECTOR_H
#define KVADRAOSDESKTOPTEAM2_METRICSCOLLECTOR_H
#include "ProcfsReader.h"
#include "metrics.h"


class MetricsCollector {
public:
    SystemMetrics collect();

private:
    ProcfsReader reader_;
};

#endif // KVADRAOSDESKTOPTEAM2_METRICSCOLLECTOR_H
