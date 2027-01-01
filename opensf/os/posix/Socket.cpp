#include "../../include/opensf/socket_handle.h"
#include <fcntl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <unistd.h>

import std;
import opensf.os.error;

namespace opensf::os
{
    namespace
    {
        std::error_code set_option(int fd, int level, int name, int value) noexcept
        {
            if (::setsockopt(fd, level, name, &value, sizeof(value)) != 0) { return errno_code(); }
            return {};
        }
    }

    std::error_code socket_handle::startup() noexcept { return {}; }

    bool socket_handle::supports_family(int family) noexcept
    {
        socket_handle probe;
        return probe.open(socket_protocol::udp, family) != std::errc::address_family_not_supported;
    }

    std::error_code socket_handle::open(socket_protocol protocol, int family) noexcept
    {
        bool tcp = protocol == socket_protocol::tcp;
        int type = tcp ? SOCK_STREAM : SOCK_DGRAM;
#ifdef SOCK_CLOEXEC
        type |= SOCK_CLOEXEC;
#endif
        socket_handle replacement(::socket(family, type, tcp ? IPPROTO_TCP : IPPROTO_UDP));
        if (replacement.get() == invalid) { return errno_code(); }
#ifndef SOCK_CLOEXEC
        if (::fcntl(replacement.get(), F_SETFD, FD_CLOEXEC) < 0) { return errno_code(); }
#endif
        swap(replacement);
        return {};
    }

    std::error_code socket_handle::bind(sockaddr const & address, int length) const noexcept
    {
        if (::bind(value_, &address, static_cast<socklen_t>(length)) != 0) { return errno_code(); }
        return {};
    }

    std::error_code socket_handle::bind_listener(
        sockaddr const & address, int length, std::error_code & reuse_error) const noexcept
    {
        reuse_error = set_option(value_, SOL_SOCKET, SO_REUSEADDR, 1);
        return bind(address, length);
    }

    std::expected<int, std::error_code> socket_handle::local_address(sockaddr & address, int capacity) const noexcept
    {
        if (capacity <= 0) { return std::unexpected(std::make_error_code(std::errc::invalid_argument)); }
        auto length = static_cast<socklen_t>(capacity);
        if (::getsockname(value_, &address, &length) != 0) { return std::unexpected(errno_code()); }
        if (length > static_cast<socklen_t>(capacity))
            return std::unexpected(std::make_error_code(std::errc::no_buffer_space));
        return static_cast<int>(length);
    }

    std::error_code socket_handle::listen(int backlog) const noexcept
    {
        if (::listen(value_, backlog) != 0) { return errno_code(); }
        return {};
    }

    std::error_code socket_handle::shutdown(int direction) const noexcept
    {
        if (value_ != invalid && ::shutdown(value_, direction) != 0) { return errno_code(); }
        return {};
    }

    std::error_code socket_handle::close() noexcept
    {
        // Linux releases the descriptor even on error. Never retry a possibly reused fd.
        if (value_ != invalid && ::close(release()) != 0) { return errno_code(); }
        return {};
    }

    std::error_code socket_handle::set_non_blocking() const noexcept
    {
        int flags = ::fcntl(value_, F_GETFL);
        if (flags < 0 || ::fcntl(value_, F_SETFL, flags | O_NONBLOCK) < 0) { return errno_code(); }
        return {};
    }

    std::error_code socket_handle::set_no_delay(bool enabled) const noexcept
    {
        return set_option(value_, IPPROTO_TCP, TCP_NODELAY, enabled);
    }

    std::expected<int, std::error_code> socket_handle::buffer_size(socket_buffer buffer) const noexcept
    {
        int value = 0;
        socklen_t length = sizeof(value);
        int option = buffer == socket_buffer::receive ? SO_RCVBUF : SO_SNDBUF;
        if (::getsockopt(value_, SOL_SOCKET, option, &value, &length) != 0) { return std::unexpected(errno_code()); }
        return value;
    }

    std::error_code socket_handle::set_buffer_size(socket_buffer buffer, int bytes) const noexcept
    {
        return set_option(value_, SOL_SOCKET, buffer == socket_buffer::receive ? SO_RCVBUF : SO_SNDBUF, bytes);
    }

    std::error_code socket_handle::enable_receive_scaling() const noexcept
    {
        // POSIX TCP stacks manage receive window scaling without a compatibility ioctl.
        return {};
    }

    std::error_code socket_handle::enable_keepalive(std::chrono::milliseconds idle) const noexcept
    {
        auto seconds = std::chrono::duration_cast<std::chrono::seconds>(idle).count();
        if (seconds <= 0 || !std::in_range<int>(seconds)) { return std::make_error_code(std::errc::invalid_argument); }
        if (auto ec = set_option(value_, SOL_SOCKET, SO_KEEPALIVE, 1)) { return ec; }
#if defined(__APPLE__)
        constexpr int idle_option = TCP_KEEPALIVE;
#else
        constexpr int idle_option = TCP_KEEPIDLE;
#endif
        if (auto ec = set_option(value_, IPPROTO_TCP, idle_option, static_cast<int>(seconds))) { return ec; }
        return set_option(value_, IPPROTO_TCP, TCP_KEEPINTVL, 1);
    }

    std::error_code socket_handle::enable_fast_loopback() const noexcept
    {
        return std::make_error_code(std::errc::operation_not_supported);
    }
}
