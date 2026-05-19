#include "service/MetricsCollector.h"

SystemMetrics MetricsCollector::collect() {
    return reader_.read_snapshot();
}
MetricsCollector::MetricsCollector(bool sort_ps) : reader_(sort_ps) { }
