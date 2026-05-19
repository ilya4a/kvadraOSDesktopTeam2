
#ifndef KVADRAOSDESKTOPTEAM2_IMETRICSCOLLECTOR_H
#define KVADRAOSDESKTOPTEAM2_IMETRICSCOLLECTOR_H
#include "metrics.h"


class IMetricsCollector {
public:
    virtual monitor::SystemMetrics collect() = 0;

    virtual ~IMetricsCollector() = default;
};


#endif // KVADRAOSDESKTOPTEAM2_IMETRICSCOLLECTOR_H
