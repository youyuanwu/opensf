#include "../../include/opensf/socket_handle.h"
#include <winsock2.h>
#include <ws2tcpip.h>
#include <mswsock.h>
#include <mstcpip.h>

import std;
import opensf.os.error;

namespace opensf::os
{
    static_assert(std::is_same_v<socket_handle::handle, SOCKET>);
    static_assert(socket_handle::invalid == INVALID_SOCKET);

    namespace
    {
        std::error_code set_option(SOCKET socket, int level, int name, int value) noexcept
        {
            if (::setsockopt(socket, level, name, reinterpret_cast<char const *>(&value), sizeof(value)) != 0)
                return native_error_code(::WSAGetLastError());
            return {};
        }

        template<class T>
        std::error_code control(SOCKET socket, DWORD code, T value) noexcept
        {
            DWORD bytes{};
            if (::WSAIoctl(socket, code, &value, sizeof(value), nullptr, 0, &bytes, nullptr, nullptr) != 0)
                return native_error_code(::WSAGetLastError());
            return {};
        }
    }

    std::error_code socket_handle::startup() noexcept
    {
        // Common and Transport use Winsock for the lifetime of the process.
        static int const status = [] {
            WSADATA data{};
            return ::WSAStartup(MAKEWORD(2, 2), &data);
        }();
        if (status != 0) { return native_error_code(status); }
        return {};
    }

    bool socket_handle::supports_family(int family) noexcept
    {
        socket_handle probe;
        return probe.open(socket_protocol::udp, family).value() != WSAEAFNOSUPPORT;
    }

    std::error_code socket_handle::open(socket_protocol protocol, int family) noexcept
    {
        if (auto error = startup()) { return error; }
        bool tcp = protocol == socket_protocol::tcp;
        socket_handle replacement(::WSASocketW(family, tcp ? SOCK_STREAM : SOCK_DGRAM,
            tcp ? IPPROTO_TCP : IPPROTO_UDP, nullptr, 0, WSA_FLAG_OVERLAPPED));
        if (replacement.get() == invalid) { return native_error_code(::WSAGetLastError()); }
        swap(replacement);
        return {};
    }

    std::error_code socket_handle::bind(sockaddr const & address, int length) const noexcept
    {
        if (::bind(value_, &address, length) != 0) { return native_error_code(::WSAGetLastError()); }
        return {};
    }

    std::error_code socket_handle::bind_listener(
        sockaddr const & address, int length, std::error_code & reuse_error) const noexcept
    {
        // SO_REUSEADDR would allow another listener to take over the same endpoint.
        reuse_error.clear();
        auto ec = bind(address, length);
        if (ec.value() == WSAEADDRINUSE || ec.value() == WSAEACCES)
            return std::make_error_code(std::errc::address_in_use);
        return ec;
    }

    std::expected<int, std::error_code> socket_handle::local_address(sockaddr & address, int capacity) const noexcept
    {
        if (capacity <= 0) { return std::unexpected(std::make_error_code(std::errc::invalid_argument)); }
        if (::getsockname(value_, &address, &capacity) != 0) { return std::unexpected(native_error_code(::WSAGetLastError())); }
        return capacity;
    }

    std::error_code socket_handle::listen(int backlog) const noexcept
    {
        if (::listen(value_, backlog) != 0) { return native_error_code(::WSAGetLastError()); }
        return {};
    }

    std::error_code socket_handle::shutdown(int direction) const noexcept
    {
        if (value_ != invalid && ::shutdown(value_, direction) != 0) { return native_error_code(::WSAGetLastError()); }
        return {};
    }

    std::error_code socket_handle::close() noexcept
    {
        if (value_ != invalid && ::closesocket(value_) != 0) { return native_error_code(::WSAGetLastError()); }
        value_ = invalid;
        return {};
    }

    std::error_code socket_handle::set_non_blocking() const noexcept
    {
        u_long enabled = 1;
        if (::ioctlsocket(value_, FIONBIO, &enabled) != 0) { return native_error_code(::WSAGetLastError()); }
        return {};
    }

    std::error_code socket_handle::set_no_delay(bool enabled) const noexcept
    {
        return set_option(value_, IPPROTO_TCP, TCP_NODELAY, enabled);
    }

    std::expected<int, std::error_code> socket_handle::buffer_size(socket_buffer buffer) const noexcept
    {
        int value = 0;
        int length = sizeof(value);
        int option = buffer == socket_buffer::receive ? SO_RCVBUF : SO_SNDBUF;
        if (::getsockopt(value_, SOL_SOCKET, option, reinterpret_cast<char *>(&value), &length) != 0)
            return std::unexpected(native_error_code(::WSAGetLastError()));
        return value;
    }

    std::error_code socket_handle::set_buffer_size(socket_buffer buffer, int bytes) const noexcept
    {
        return set_option(value_, SOL_SOCKET, buffer == socket_buffer::receive ? SO_RCVBUF : SO_SNDBUF, bytes);
    }

    std::error_code socket_handle::enable_receive_scaling() const noexcept
    {
        WSA_COMPATIBILITY_MODE mode{WsaBehaviorReceiveBuffering, NTDDI_WIN8};
        return control(value_, SIO_SET_COMPATIBILITY_MODE, mode);
    }

    std::error_code socket_handle::enable_keepalive(std::chrono::milliseconds idle) const noexcept
    {
        if (idle.count() <= 0 || !std::in_range<ULONG>(idle.count())) { return native_error_code(WSAEINVAL); }
        tcp_keepalive settings{TRUE, static_cast<ULONG>(idle.count()), 1000};
        return control(value_, SIO_KEEPALIVE_VALS, settings);
    }

    std::error_code socket_handle::enable_fast_loopback() const noexcept
    {
        return control(value_, SIO_LOOPBACK_FAST_PATH, BOOL{TRUE});
    }
}
