#ifndef KVADRAOSDESKTOPTEAM2_METRICSCOLLECTOR_H
#define KVADRAOSDESKTOPTEAM2_METRICSCOLLECTOR_H

#include "IMetricsCollector.h"
#include "ProcfsReader.h"
#include "metrics.h"

class MetricsCollector : public IMetricsCollector {
  public:
    monitor::SystemMetrics collect() override;
    MetricsCollector(bool sort_ps = false);

  private:
    ProcfsReader reader_;
};

#endif // KVADRAOSDESKTOPTEAM2_METRICSCOLLECTOR_H
