module;

#include <asio/buffer.hpp>
#include <asio/bind_allocator.hpp>
#include <asio/executor_work_guard.hpp>
#include <asio/error.hpp>
#include <asio/experimental/channel.hpp>
#include <asio/io_context.hpp>
#include <asio/ip/address.hpp>
#include <asio/ip/tcp.hpp>
#include <asio/ip/udp.hpp>
#include <asio/post.hpp>
#include <asio/read_until.hpp>
#include <asio/steady_timer.hpp>
#include <asio/write.hpp>

export module opensf.asio;

export namespace asio
{
    using ::asio::async_read_until;
    using ::asio::async_write;
    using ::asio::bind_allocator;
    using ::asio::buffer;
    using ::asio::const_buffer;
    using ::asio::dynamic_buffer;
    using ::asio::io_context;
    using ::asio::make_work_guard;
    using ::asio::mutable_buffer;
    using ::asio::post;
    using ::asio::steady_timer;

    namespace error
    {
        using ::asio::error::connection_reset;
        using ::asio::error::eof;
        using ::asio::error::make_error_code;
        using ::asio::error::operation_aborted;
    }

    namespace experimental
    {
        using ::asio::experimental::channel;
    }

    namespace ip
    {
        using ::asio::ip::address;
        using ::asio::ip::address_v4;
        using ::asio::ip::address_v6;
        using ::asio::ip::make_address;
        using ::asio::ip::make_address_v4;
        using ::asio::ip::tcp;
        using ::asio::ip::udp;
    }
}
