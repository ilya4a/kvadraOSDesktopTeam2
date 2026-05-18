#include "../include/MetricsCollector.h"

SystemMetrics MetricsCollector::collect() {
    return reader_.read_snapshot();
}
