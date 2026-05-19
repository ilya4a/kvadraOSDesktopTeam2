#include "net/Server.h"

#include "service/metrics_json.h"
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>
#include <nlohmann/json.hpp>

#include <cstdlib>
#include <fstream>
#include <memory>
#include <string>
#include <utility>

namespace beast = boost::beast;
namespace http = beast::http;
namespace net = boost::asio;
using tcp = net::ip::tcp;

namespace {

    std::string read_file(const std::filesystem::path& path) {
        std::ifstream file(path, std::ios::binary);
        if (!file) {
            return {};
        }

        std::ostringstream ss;
        ss << file.rdbuf();
        return ss.str();
    }

    std::string mime_type(const std::string& path) {
        if (path.ends_with(".html")) return "text/html; charset=utf-8";
        if (path.ends_with(".css"))  return "text/css; charset=utf-8";
        if (path.ends_with(".js"))   return "application/javascript; charset=utf-8";
        if (path.ends_with(".json")) return "application/json; charset=utf-8";
        return "text/plain; charset=utf-8";
    }

class HttpSession : public std::enable_shared_from_this<HttpSession> {
public:
    HttpSession(tcp::socket socket, IMetricsCollector& metrics_provider)
        : stream_(std::move(socket))
        , metrics_provider_(metrics_provider) {}

    void run() {
        do_read();
    }

private:
    beast::tcp_stream stream_;
    beast::flat_buffer buffer_;
    http::request<http::string_body> request_;
    IMetricsCollector& metrics_provider_;

    void do_read() {
        auto self = shared_from_this();

        http::async_read(
            stream_,
            buffer_,
            request_,
            [self](beast::error_code ec, std::size_t) {
                if (ec == http::error::end_of_stream) {
                    self->do_close();
                    return;
                }
                if (ec) {
                    return;
                }
                self->handle_request();
            }
        );
    }

        void handle_request() {
    auto self = shared_from_this();

    auto response = std::make_shared<http::response<http::string_body>>();

    bool const is_head = (request_.method() == http::verb::head);

    if (request_.method() != http::verb::get && request_.method() != http::verb::head) {
        response->result(http::status::method_not_allowed);
        response->version(request_.version());
        response->set(http::field::content_type, "text/plain; charset=utf-8");
        response->body() = "Only GET / HEAD are supported";
        response->prepare_payload();
        return http::async_write(stream_, *response,
            [self, response](beast::error_code, std::size_t) {
                self->do_close();
            });
    }

    const std::string target = std::string(request_.target());

    if (target == "/api/metrics") {
        const monitor::SystemMetrics metrics = metrics_provider_.collect();
        nlohmann::json j = metrics;

        response->result(http::status::ok);
        response->version(request_.version());
        response->set(http::field::content_type, "application/json; charset=utf-8");
        response->set(http::field::access_control_allow_origin, "*");
        response->body() = j.dump(2);
        if (is_head) response->body().clear();
        response->prepare_payload();
        return http::async_write(stream_, *response,
            [self, response](beast::error_code, std::size_t) {
                self->do_close();
            });
    }

    std::filesystem::path file_path;
    if (target == "/") {
        file_path = "frontend/index.html";
    } else if (target == "/styles.css") {
        file_path = "frontend/styles.css";
    } else if (target == "/dist/main.js") {
        file_path = "frontend/dist/main.js";
    } else {
        response->result(http::status::not_found);
        response->version(request_.version());
        response->set(http::field::content_type, "text/plain; charset=utf-8");
        response->body() = "Not found";
        response->prepare_payload();
        return http::async_write(stream_, *response,
            [self, response](beast::error_code, std::size_t) {
                self->do_close();
            });
    }

    const std::string body = read_file(file_path);
    if (body.empty()) {
        response->result(http::status::not_found);
        response->version(request_.version());
        response->set(http::field::content_type, "text/plain; charset=utf-8");
        response->body() = "Static file not found";
        response->prepare_payload();
        return http::async_write(stream_, *response,
            [self, response](beast::error_code, std::size_t) {
                self->do_close();
            });
    }

    response->result(http::status::ok);
    response->version(request_.version());
    response->set(http::field::content_type, mime_type(file_path.string()));
    response->set(http::field::access_control_allow_origin, "*");
    response->body() = body;
    if (is_head) response->body().clear();
    response->prepare_payload();

    http::async_write(stream_, *response,
        [self, response](beast::error_code, std::size_t) {
            self->do_close();
        });
}

// void handle_request() {
//     auto self = shared_from_this();
//
//     auto response = std::make_shared<http::response<http::string_body>>();
//
//     if (request_.method() != http::verb::get) {
//         response->result(http::status::method_not_allowed);
//         response->version(request_.version());
//         response->set(http::field::content_type, "text/plain; charset=utf-8");
//         response->body() = "Only GET is supported";
//         response->prepare_payload();
//
//         http::async_write(stream_, *response,
//             [self, response](beast::error_code, std::size_t) {
//                 self->do_close();
//             });
//         return;
//     }
//
//     const std::string target = std::string(request_.target());
//         std::cerr << "DEBUG target: '" << target << "'" << std::endl;
//
//
//     if (target == "/api/metrics") {
//         const monitor::SystemMetrics metrics = metrics_provider_.collect();
//         nlohmann::json j = metrics;
//
//         response->result(http::status::ok);
//         response->version(request_.version());
//         response->set(http::field::content_type, "application/json; charset=utf-8");
//         response->set(http::field::access_control_allow_origin, "*");
//         response->body() = j.dump(2);
//         response->prepare_payload();
//
//         http::async_write(stream_, *response,
//             [self, response](beast::error_code, std::size_t) {
//                 self->do_close();
//             });
//         return;
//     }
//
//     std::filesystem::path file_path;
//
//     if (target == "/") {
//         file_path = "frontend/index.html";
//     } else if (target == "/styles.css") {
//         file_path = "frontend/styles.css";
//     } else if (target == "/dist/main.js") {
//         file_path = "frontend/dist/main.js";
//     } else {
//         response->result(http::status::not_found);
//         response->version(request_.version());
//         response->set(http::field::content_type, "text/plain; charset=utf-8");
//         response->body() = "Not found";
//         response->prepare_payload();
//
//         http::async_write(stream_, *response,
//             [self, response](beast::error_code, std::size_t) {
//                 self->do_close();
//             });
//         return;
//     }
//
//     const std::string body = read_file(file_path);
//     if (body.empty()) {
//         response->result(http::status::not_found);
//         response->version(request_.version());
//         response->set(http::field::content_type, "text/plain; charset=utf-8");
//         response->body() = "Static file not found";
//         response->prepare_payload();
//
//         http::async_write(stream_, *response,
//             [self, response](beast::error_code, std::size_t) {
//                 self->do_close();
//             });
//         return;
//     }
//
//     response->result(http::status::ok);
//     response->version(request_.version());
//     response->set(http::field::content_type, mime_type(file_path.string()));
//     response->body() = body;
//     response->prepare_payload();
//
//     http::async_write(stream_, *response,
//         [self, response](beast::error_code, std::size_t) {
//             self->do_close();
//         });
//     }

    void do_close() {
        beast::error_code ec;
        stream_.socket().shutdown(tcp::socket::shutdown_send, ec);
    }
};

} // namespace

Server::Server(std::uint16_t port, IMetricsCollector& metrics_provider)
    : io_context_(1)
    , acceptor_(io_context_)
    , metrics_provider_(metrics_provider)
{
    beast::error_code ec;

    tcp::endpoint endpoint(tcp::v4(), port);

    acceptor_.open(endpoint.protocol(), ec);
    if (ec) {
        throw beast::system_error(ec);
    }

    acceptor_.set_option(net::socket_base::reuse_address(true), ec);
    if (ec) {
        throw beast::system_error(ec);
    }

    acceptor_.bind(endpoint, ec);
    if (ec) {
        throw beast::system_error(ec);
    }

    acceptor_.listen(net::socket_base::max_listen_connections, ec);
    if (ec) {
        throw beast::system_error(ec);
    }
}

void Server::run() {
    do_accept();
    io_context_.run();
}

void Server::stop() {
    beast::error_code ec;
    acceptor_.close(ec);
    io_context_.stop();
}

void Server::do_accept() {
    acceptor_.async_accept(
        [this](beast::error_code ec, tcp::socket socket) {
            if (!ec) {
                std::make_shared<HttpSession>(std::move(socket), metrics_provider_)->run();
            }

            if (acceptor_.is_open()) {
                do_accept();
            }
        }
    );
}