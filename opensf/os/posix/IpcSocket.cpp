module;

#include <exception>
#include <asio/posix/stream_descriptor.hpp>
#include <asio/post.hpp>
#include <asio/steady_timer.hpp>
#include <asio/thread_pool.hpp>
#include <cerrno>
#include <fcntl.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

module opensf.os.ipc_socket;
import std;
import opensf.os.error;

namespace opensf::os::ipc_socket
{
    namespace
    {
        sockaddr_un endpoint(std::uint64_t address)
        {
            // The full zero-padded address, not just the first nine bytes, names the abstract socket.
            sockaddr_un value{};
            value.sun_family = AF_UNIX;
            std::memcpy(value.sun_path + 1, &address, sizeof(address));
            return value;
        }

        int duplicate(int fd)
        {
            int copy;
            do { copy = ::fcntl(fd, F_DUPFD_CLOEXEC, 3); } while (copy < 0 && errno == EINTR);
            return copy;
        }

        result socket_result(int fd)
        {
            if (fd < 0) return std::unexpected(errno_code());
            if (fd != 0) return fd;
            // KAWIpc reserves zero for a closed pipe.
            auto copy = duplicate(fd);
            auto error = errno_code();
            ::close(fd);
            if (copy < 0) return std::unexpected(error);
            return copy;
        }

        result open_socket()
        {
            return socket_result(::socket(AF_UNIX, SOCK_SEQPACKET | SOCK_NONBLOCK | SOCK_CLOEXEC, 0));
        }

        constexpr std::size_t max_rights = 253; // Linux SCM_MAX_FD

        result transfer_rights(int fd, std::span<std::byte const> outgoing, std::span<std::byte> incoming)
        {
            alignas(cmsghdr) std::byte control[CMSG_SPACE(max_rights * sizeof(int))]{};
            msghdr message{};
            message.msg_control = control;
            if (!outgoing.empty())
            {
                message.msg_controllen = CMSG_SPACE(outgoing.size());
                auto header = CMSG_FIRSTHDR(&message);
                header->cmsg_level = SOL_SOCKET;
                header->cmsg_type = SCM_RIGHTS;
                header->cmsg_len = CMSG_LEN(outgoing.size());
                std::memcpy(CMSG_DATA(header), outgoing.data(), outgoing.size());
                auto sent = ::sendmsg(fd, &message, MSG_EOR | MSG_DONTWAIT | MSG_NOSIGNAL);
                if (sent < 0) return std::unexpected(errno_code());
                return static_cast<int>(sent);
            }

            // Legacy peers may attach data to SCM_RIGHTS. Report the bounded byte
            // count, but only put the received descriptors in the caller's buffer.
            std::byte payload[max_rights * sizeof(int)];
            iovec data{payload, incoming.size()};
            message.msg_iov = &data;
            message.msg_iovlen = 1;
            message.msg_controllen = sizeof(control);
            auto received = ::recvmsg(fd, &message, MSG_DONTWAIT | MSG_CMSG_CLOEXEC);
            if (received < 0) return std::unexpected(errno_code());
            auto header = CMSG_FIRSTHDR(&message);
            if (!header && !received && !(message.msg_flags & (MSG_TRUNC | MSG_CTRUNC)))
                return std::unexpected(std::make_error_code(std::errc::broken_pipe));
            if (header && header->cmsg_level == SOL_SOCKET && header->cmsg_type == SCM_RIGHTS &&
                header->cmsg_len == CMSG_LEN(incoming.size()) && !(message.msg_flags & MSG_CTRUNC) &&
                !CMSG_NXTHDR(&message, header))
            {
                std::memcpy(incoming.data(), CMSG_DATA(header), incoming.size());
                return static_cast<int>(received);
            }
            // recvmsg installs the received descriptors even if the packet is rejected.
            for (; header; header = CMSG_NXTHDR(&message, header))
            {
                if (header->cmsg_level != SOL_SOCKET || header->cmsg_type != SCM_RIGHTS) continue;
                auto count = (header->cmsg_len - CMSG_LEN(0)) / sizeof(int);
                for (std::size_t i = 0; i < count; ++i) ::close(reinterpret_cast<int *>(CMSG_DATA(header))[i]);
            }
            return std::unexpected(std::make_error_code(std::errc::invalid_argument));
        }

        enum class action { accept, connect, connecting, send, receive };
        using descriptor = asio::posix::stream_descriptor;

        struct operation : std::enable_shared_from_this<operation>
        {
            struct cancel
            {
                operation & op;
                void operator()() const noexcept { op.cancel_wait(std::errc::operation_canceled); }
            };

            operation(asio::thread_pool & pool, action type, completion done, std::stop_token stop,
                std::stop_token shutdown)
                : socket(pool), type(type), done(std::move(done)),
                  on_stop(stop, cancel{*this}), on_shutdown(shutdown, cancel{*this}) {}

            std::mutex lock;
            descriptor socket;
            action type;
            completion done;
            std::error_code stopped;
            std::optional<asio::steady_timer> deadline;
            std::uint64_t address{};
            std::span<std::byte const> outgoing;
            std::span<std::byte> incoming;
            bool rights{};
            std::stop_callback<cancel> on_stop;
            std::stop_callback<cancel> on_shutdown;

            void cancel_wait(std::errc reason) noexcept
            {
                std::lock_guard guard(lock);
                if (!stopped) stopped = std::make_error_code(reason);
                std::error_code ignored;
                socket.cancel(ignored);
            }

            result attempt()
            {
                int fd = socket.native_handle();
                switch (type)
                {
                case action::accept:
                    return socket_result(::accept4(fd, nullptr, nullptr, SOCK_NONBLOCK | SOCK_CLOEXEC));
                case action::connect:
                {
                    auto peer = endpoint(address);
                    if (::connect(fd, reinterpret_cast<sockaddr *>(&peer), sizeof(peer)) == 0) return socket.release();
                    auto error = errno_code();
                    if (error != std::errc::operation_in_progress) return std::unexpected(error);
                    type = action::connecting;
                    deadline.emplace(socket.get_executor(), std::chrono::seconds(1));
                    deadline->async_wait([weak = weak_from_this()](std::error_code ec) {
                        if (!ec)
                        {
                            if (auto op = weak.lock()) op->cancel_wait(std::errc::timed_out);
                        }
                    });
                    return std::unexpected(std::make_error_code(std::errc::operation_would_block));
                }
                case action::connecting:
                {
                    int error{};
                    socklen_t length = sizeof(error);
                    if (::getsockopt(fd, SOL_SOCKET, SO_ERROR, &error, &length) != 0) return std::unexpected(errno_code());
                    if (error) return std::unexpected(native_error_code(error));
                    return socket.release();
                }
                case action::send:
                case action::receive:
                    if (rights) return transfer_rights(fd, outgoing, incoming);
                    auto bytes = type == action::send
                        ? ::send(fd, outgoing.data(), outgoing.size(), MSG_DONTWAIT | MSG_NOSIGNAL)
                        : ::recv(fd, incoming.data(), incoming.size(), MSG_DONTWAIT);
                    if (bytes < 0) return std::unexpected(errno_code());
                    if (!bytes && type == action::receive) return std::unexpected(std::make_error_code(std::errc::broken_pipe));
                    return static_cast<int>(bytes);
                }
                std::terminate();
            }

            void run(std::error_code error = {})
            {
                std::unique_lock guard(lock);
                result value;
                try
                {
                    if (stopped) value = std::unexpected(stopped);
                    else if (error) value = std::unexpected(native_error_code(error.value()));
                    else
                    {
                        do { value = attempt(); }
                        while (!value && (value.error() == std::errc::interrupted ||
                            (type == action::accept && value.error() == std::errc::connection_aborted)));
                        if (!value && value.error() == std::errc::operation_would_block && type != action::connect)
                        {
                            auto read = type == action::receive || type == action::accept;
                            socket.async_wait(read ? descriptor::wait_read : descriptor::wait_write,
                                [self = shared_from_this()](std::error_code ec) { self->run(ec); });
                            return;
                        }
                    }
                }
                catch (std::bad_alloc const &) { value = std::unexpected(std::make_error_code(std::errc::not_enough_memory)); }
                catch (std::system_error const & e) { value = std::unexpected(native_error_code(e.code().value())); }

                deadline.reset();
                std::error_code ignored;
                socket.close(ignored);
                guard.unlock();
                done(value);
            }
        };
    }

    result listen(std::uint64_t address) noexcept
    {
        auto socket = open_socket();
        if (!socket) return socket;
        auto local = endpoint(address);
        if (::bind(*socket, reinterpret_cast<sockaddr *>(&local), sizeof(local)) || ::listen(*socket, 1024))
        {
            auto error = errno_code();
            ::close(*socket);
            return std::unexpected(error);
        }
        return socket;
    }

    void close(int socket) noexcept
    {
        ::shutdown(socket, SHUT_RDWR);
        ::close(socket);
    }

    struct service::impl
    {
        asio::thread_pool pool{1};
        std::stop_source shutdown;

        ~impl()
        {
            shutdown.request_stop();
            pool.join();
        }

        std::error_code submit(action type, int fd, completion done, std::stop_token stop,
            std::uint64_t address = 0, std::span<std::byte const> outgoing = {},
            std::span<std::byte> incoming = {}, bool rights = false)
        try
        {
            auto size = outgoing.size() + incoming.size();
            if (!done || (rights && (!size || size % sizeof(int) || size > max_rights * sizeof(int))))
                return std::make_error_code(std::errc::invalid_argument);
            auto op = std::make_shared<operation>(pool, type, std::move(done), stop, shutdown.get_token());
            std::lock_guard guard(op->lock);
            if (op->stopped) return op->stopped;
            auto owned = type == action::connect ? open_socket() : socket_result(duplicate(fd));
            if (!owned) return owned.error();
            struct cleanup
            {
                int fd;
                ~cleanup() { if (fd >= 0) ::close(fd); }
            } copy{*owned};
            std::error_code error;
            op->socket.assign(copy.fd, error);
            if (error) return native_error_code(error.value());
            copy.fd = -1;
            op->address = address;
            op->outgoing = outgoing;
            op->incoming = incoming;
            op->rights = rights;
            asio::post(pool, [op] { op->run(); });
            return {};
        }
        catch (std::bad_alloc const &) { return std::make_error_code(std::errc::not_enough_memory); }
        catch (std::system_error const & e) { return native_error_code(e.code().value()); }
    };

    service::service() : impl_(std::make_unique<impl>()) {}
    service::~service() = default;

    std::error_code service::async_accept(int listener, completion done, std::stop_token stop)
    {
        return impl_->submit(action::accept, listener, std::move(done), stop);
    }

    std::error_code service::async_connect(std::uint64_t address, completion done, std::stop_token stop)
    {
        return impl_->submit(action::connect, -1, std::move(done), stop, address);
    }

    std::error_code service::async_send(int socket, std::span<std::byte const> data, bool descriptors,
        completion done, std::stop_token stop)
    {
        return impl_->submit(action::send, socket, std::move(done), stop, 0, data, {}, descriptors);
    }

    std::error_code service::async_receive(int socket, std::span<std::byte> data, bool descriptors,
        completion done, std::stop_token stop)
    {
        return impl_->submit(action::receive, socket, std::move(done), stop, 0, {}, data, descriptors);
    }
}
