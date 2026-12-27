module;

#include <exec/asio/asio_thread_pool.hpp>
#include <exec/asio/use_sender.hpp>

export module opensf.net;
export import opensf.asio;
export import opensf.stdexec;

export namespace experimental::execution::asio
{
    using ::exec::asio::asio_thread_pool;
    using ::exec::asio::use_sender;
}
