#include <cstdio>
#include <exec/asio/use_sender.hpp>
#include <exec/task.hpp>
#include <opensf/fabric_runtime.h>

#include "retail/native/ShutdownSignal.h"

import std;
import opensf.samples.tcpserver;

namespace
{
    using tcp = asio::ip::tcp;

    constexpr wchar_t ServiceType[] = L"EchoServiceType";

    exec::task<void> Echo(tcp::socket socket)
    {
        std::array<char, 8192> buffer;
        for (;;)
        {
            auto count = co_await socket.async_read_some(asio::buffer(buffer), exec::asio::use_sender);
            co_await asio::async_write(socket, asio::buffer(buffer, count), exec::asio::use_sender);
        }
    }

    class EchoService
    {
    public:
        exec::task<std::string> open(opensf::stateless_partition)
        {
            std::lock_guard lock(mutex_);
            if (closed_) { throw opensf::hresult_error(FABRIC_E_OBJECT_CLOSED); }
            server_ = std::make_unique<OpenSF::TcpServer>(Echo);
            co_return "127.0.0.1:" + std::to_string(server_->Port());
        }

        exec::task<void> close()
        {
            abort();
            co_return;
        }

        void abort() noexcept
        {
            std::lock_guard lock(mutex_);
            closed_ = true;
            server_.reset();
        }

    private:
        std::mutex mutex_;
        std::unique_ptr<OpenSF::TcpServer> server_;
        bool closed_ = false;
    };

    exec::task<opensf::runtime> Start()
    {
        auto runtime = co_await opensf::runtime::create();
        co_await runtime.register_stateless_service<EchoService>(ServiceType);
        co_return runtime;
    }
}

int main()
try
{
    if (!ShutdownSignal::Install()) { std::perror("EchoService shutdown handler"); return 1; }
    auto runtime = stdexec::sync_wait(Start());
    if (!runtime) { std::fprintf(stderr, "EchoService startup stopped\n"); return 1; }
    if (!ShutdownSignal::Wait()) { std::perror("EchoService shutdown wait"); return 1; }
    return 0;
}
catch (opensf::hresult_error const & error)
{
    std::fprintf(stderr, "EchoService startup failed: %x\n", error.code());
    return 1;
}
