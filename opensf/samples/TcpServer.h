#pragma once

#include <exec/asio/asio_thread_pool.hpp>
#include <exec/asio/use_sender.hpp>
#include <exec/async_scope.hpp>
#include <exec/task.hpp>
#include <chrono>
#include <cstdio>
#include <functional>

namespace OpenSF
{
    class TcpServer
    {
        using tcp = asio::ip::tcp;
        using Handler = std::function<exec::task<void>(tcp::socket)>;

    public:
        explicit TcpServer(Handler handler)
            : listener_(pool_.get_executor(), {asio::ip::address_v4::loopback(), 0}),
              port_(listener_.local_endpoint().port()),
              handler_(std::move(handler))
        {
            Spawn(Accept());
        }

        ~TcpServer()
        {
            // Serialize cancellation with socket operations and keep the scheduler
            // alive until every session (including any pending COM End) has drained.
            stdexec::sync_wait(stdexec::schedule(pool_.get_scheduler()) |
                stdexec::then([this] { scope_.request_stop(); }));
            stdexec::sync_wait(scope_.on_empty());
        }

        unsigned short Port() const { return port_; }

    private:
        void Spawn(exec::task<void> task)
        {
            scope_.spawn(stdexec::starts_on(pool_.get_scheduler(), std::move(task)) |
                stdexec::upon_error([](std::exception_ptr failure) noexcept
                {
                    try
                    {
                        std::rethrow_exception(failure);
                    }
                    catch (std::system_error const & error)
                    {
                        if (error.code() != asio::error::eof && error.code() != asio::error::connection_reset)
                        {
                            std::fprintf(stderr, "TCP operation failed: %s\n", error.what());
                        }
                    }
                    catch (std::exception const & error)
                    {
                        std::fprintf(stderr, "TCP task failed: %s\n", error.what());
                    }
                }));
        }

        exec::task<void> Accept()
        {
            while (!scope_.get_stop_token().stop_requested())
            {
                try
                {
                    auto socket = co_await listener_.async_accept(exec::asio::use_sender);
                    Spawn(handler_(std::move(socket)));
                    continue;
                }
                catch (std::system_error const & error)
                {
                    std::fprintf(stderr, "Accept failed: %s\n", error.what());
                }
                asio::steady_timer retry(pool_.get_executor(), std::chrono::seconds(1));
                co_await retry.async_wait(exec::asio::use_sender);
            }
        }

        exec::asio::asio_thread_pool pool_{1};
        exec::async_scope scope_;
        tcp::acceptor listener_;
        unsigned short const port_;
        Handler handler_;
    };
}
