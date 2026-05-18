#include <iostream>

#include "../include/MetricsCollector.h"

int main() {

    MetricsCollector m;
    SystemMetrics met = m.collect();

    return 0;
}
