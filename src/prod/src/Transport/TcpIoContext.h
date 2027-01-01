#pragma once

#include <thread>
#include <vector>

import opensf.asio;

namespace Transport
{
    class TcpIoService
    {
    public:
        explicit TcpIoService(unsigned concurrency)
        {
            workers_.reserve(concurrency);
            for (unsigned i = 0; i < concurrency; ++i)
            {
                workers_.emplace_back([this] { context.run(); });
            }
        }

        ~TcpIoService() { context.stop(); }

        asio::io_context context;

    private:
        std::vector<std::jthread> workers_;
        decltype(asio::make_work_guard(context)) work_ = asio::make_work_guard(context);
    };

    asio::io_context & TcpIoContext();
}
