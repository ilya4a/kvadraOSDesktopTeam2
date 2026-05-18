
#include "../include/MetricsCollector.h"

int main() {

    MetricsCollector m;
    SystemMetrics met = m.collect();
    met.print();
    return 0;
}
