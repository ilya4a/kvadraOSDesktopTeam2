#ifndef KVADRAOSDESKTOPTEAM2_SERVER_H
#define KVADRAOSDESKTOPTEAM2_SERVER_H

#include <boost/asio.hpp>
#include "service/IMetricsCollector.h"
class Server {
public:
    using tcp = boost::asio::ip::tcp;

    Server(std::uint16_t port, IMetricsCollector& metrics_provider);

    Server(const Server&) = delete;
    Server& operator=(const Server&) = delete;

    void run();
    void stop();

private:
    void do_accept();
    
    boost::asio::io_context io_context_;
    tcp::acceptor acceptor_;
    IMetricsCollector& metrics_provider_;
};


#endif // KVADRAOSDESKTOPTEAM2_SERVER_H
