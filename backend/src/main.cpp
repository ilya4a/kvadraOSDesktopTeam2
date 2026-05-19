
#include <atomic>
#include <csignal>


#include "net/Server.h"
#include "service/MetricsCollector.h"


std::atomic<bool> keep_running{true};

void signal_handler(int signum) {
    if (signum == SIGINT || signum == SIGTERM) {
        keep_running = false;
    }
}

int main() {
    try {
        std::signal(SIGINT, signal_handler);
        std::signal(SIGTERM, signal_handler);

        MetricsCollector collector;
        const std::uint16_t port = 8080;
        Server server(port, collector);

        std::thread server_thread([&server]() {
            std::cout << "Server starting on port 8080...\n";
            server.run();
            std::cout << "Server stopped.\n";
        });

        while (keep_running) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }

        std::cout << "Shutting down...\n";
        server.stop();
        if (server_thread.joinable()) {
            server_thread.join();
        }
    } catch (const std::exception& ex) {
        std::cerr << "Fatal error: " << ex.what() << std::endl;
        return 1;
    }

    return 0;
}

// int main() {
//
//     MetricsCollector m;
//     SystemMetrics met = m.collect();
//     met.print();
//     return 0;
// }
