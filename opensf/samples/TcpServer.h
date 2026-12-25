#pragma once

#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/asio/write.hpp>
#include <chrono>
#include <cstdio>
#include <functional>
#include <thread>

namespace OpenSF
{
    class TcpServer
    {
        using tcp = boost::asio::ip::tcp;
        using SocketError = boost::system::error_code;

    public:
        explicit TcpServer(std::function<void(tcp::socket)> accept)
            : listener_(io_, {boost::asio::ip::address_v4::loopback(), 0}),
              port_(listener_.local_endpoint().port()),
              accept_(std::move(accept))
        {
            Accept();
            worker_ = std::thread([this] { io_.run(); });
        }

        ~TcpServer()
        {
            io_.stop();
            worker_.join();
        }

        unsigned short Port() const { return port_; }

    private:
        void Accept()
        {
            listener_.async_accept([this](SocketError error, tcp::socket socket)
            {
                if (error)
                {
                    std::fprintf(stderr, "Accept failed: %s\n", error.message().c_str());
                    retry_.expires_after(std::chrono::seconds(1));
                    retry_.async_wait([this](SocketError error) { if (!error) { Accept(); } });
                    return;
                }
                accept_(std::move(socket));
                Accept();
            });
        }

        boost::asio::io_context io_;
        tcp::acceptor listener_;
        unsigned short const port_;
        std::function<void(tcp::socket)> accept_;
        boost::asio::steady_timer retry_{io_};
        std::thread worker_;
    };
}
