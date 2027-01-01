export module opensf.net.tcp;

import std;
export import opensf.asio;
export import opensf.os.socket;

export namespace opensf::net
{
    class tcp_listener
    {
    public:
        explicit tcp_listener(asio::io_context & context) : acceptor_(context) {}

        std::error_code assign(asio::ip::tcp protocol, os::socket_handle listener)
        {
            std::error_code ec;
            acceptor_.assign(protocol, listener.get(), ec);
            if (!ec) listener.release();
            return ec;
        }

        bool is_open() const { return acceptor_.is_open(); }

        std::error_code close()
        {
            std::error_code ec;
            acceptor_.close(ec);
            return ec;
        }

        template<class Handler>
        void async_accept(Handler done)
        {
            auto remote = std::make_shared<asio::ip::tcp::endpoint>();
            acceptor_.async_accept(*remote, [remote, done = std::move(done)](
                std::error_code ec, asio::ip::tcp::socket peer) mutable
            {
                os::socket_handle handle;
                if (ec == asio::error::make_error_code(asio::error::operation_aborted))
                    ec = std::make_error_code(std::errc::operation_canceled);
                if (!ec) peer.non_blocking(true, ec);
                if (!ec) handle = os::socket_handle(peer.release(ec));
                done(ec, std::move(handle), *remote);
            });
        }

    private:
        asio::ip::tcp::acceptor acceptor_;
    };

    class tcp_socket
    {
        // An Asio composed write can initiate another partial write while
        // the caller starts a read or closes the socket on a different thread.
        struct state
        {
            explicit state(asio::io_context & context) : socket(context) {}

            using executor_type = asio::ip::tcp::socket::executor_type;
            executor_type get_executor() { return socket.get_executor(); }

            template<class Buffers, class Handler>
            void async_write_some(Buffers const & buffers, Handler && handler)
            {
                std::lock_guard guard(lock);
                socket.async_write_some(buffers, std::forward<Handler>(handler));
            }

            std::error_code result(std::error_code ec)
            {
                // A close between partial writes can yield bad_descriptor instead
                // of operation_aborted. Never report a queued success after close.
                std::lock_guard guard(lock);
                if (!socket.is_open() || ec == asio::error::make_error_code(asio::error::operation_aborted))
                    return std::make_error_code(std::errc::operation_canceled);
                return ec;
            }

            std::mutex lock;
            asio::ip::tcp::socket socket;
        };

    public:
        explicit tcp_socket(asio::io_context & context) : state_(std::make_shared<state>(context)) {}
        tcp_socket(tcp_socket const &) = delete;
        tcp_socket & operator=(tcp_socket const &) = delete;
        ~tcp_socket() { close(); }

        std::error_code assign(asio::ip::tcp protocol, os::socket_handle handle)
        {
            std::lock_guard guard(state_->lock);
            std::error_code ec;
            state_->socket.assign(protocol, handle.get(), ec);
            if (!ec)
            {
                handle.release();
                state_->socket.non_blocking(true, ec);
            }
            return ec;
        }

        // Transfer only after connect completion, before submitting data I/O.
        os::socket_handle release(std::error_code & ec)
        {
            std::lock_guard guard(state_->lock);
            return os::socket_handle(state_->socket.release(ec));
        }

        template<class Handler>
        void async_connect(asio::ip::tcp::endpoint const & remote, Handler done)
        {
            std::lock_guard guard(state_->lock);
            state_->socket.async_connect(remote, [owner = state_, done = std::move(done)](std::error_code ec) mutable
            {
                done(owner->result(ec));
            });
        }

        // Keep the descriptors and payloads alive until completion. One read and
        // one write may overlap; each successful write covers the entire batch.
        template<class Handler>
        void async_write(std::span<asio::const_buffer const> buffers, Handler done)
        {
            asio::async_write(*state_, buffers,
                [owner = state_, done = std::move(done)](std::error_code ec, std::size_t count) mutable
                {
                    done(owner->result(ec), count);
                });
        }

        template<class Handler>
        void async_read_some(std::span<asio::mutable_buffer const> buffers, Handler done)
        {
            std::lock_guard guard(state_->lock);
            state_->socket.async_read_some(buffers,
                [owner = state_, done = std::move(done)](std::error_code ec, std::size_t count) mutable
                {
                    if (ec == asio::error::make_error_code(asio::error::eof)) ec.clear();
                    done(owner->result(ec), count);
                });
        }

        std::error_code shutdown_send()
        {
            std::lock_guard guard(state_->lock);
            std::error_code ec;
            state_->socket.shutdown(asio::ip::tcp::socket::shutdown_send, ec);
            return ec;
        }

        std::error_code close()
        {
            std::lock_guard guard(state_->lock);
            std::error_code ec;
            state_->socket.close(ec);
            return ec;
        }

    private:
        std::shared_ptr<state> state_;
    };
}
