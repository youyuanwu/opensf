module;

#include <asio/buffer.hpp>
#include <asio/error.hpp>
#include <asio/experimental/channel.hpp>
#include <asio/io_context.hpp>
#include <asio/ip/address_v4.hpp>
#include <asio/ip/tcp.hpp>
#include <asio/read_until.hpp>
#include <asio/steady_timer.hpp>
#include <asio/write.hpp>

export module opensf.asio;

export namespace asio
{
    using ::asio::async_read_until;
    using ::asio::async_write;
    using ::asio::buffer;
    using ::asio::dynamic_buffer;
    using ::asio::io_context;
    using ::asio::steady_timer;

    namespace error
    {
        using ::asio::error::connection_reset;
        using ::asio::error::eof;
    }

    namespace experimental
    {
        using ::asio::experimental::channel;
    }

    namespace ip
    {
        using ::asio::ip::address_v4;
        using ::asio::ip::make_address_v4;
        using ::asio::ip::tcp;
    }
}
