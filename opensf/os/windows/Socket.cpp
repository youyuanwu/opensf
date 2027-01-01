#include "../../include/opensf/socket_handle.h"
#include <winsock2.h>
#include <ws2tcpip.h>
#include <mstcpip.h>

import std;
import opensf.os.error;

namespace opensf::os
{
    static_assert(std::is_same_v<socket_handle::handle, SOCKET>);
    static_assert(socket_handle::invalid == INVALID_SOCKET);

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

    std::error_code socket_handle::enable_fast_loopback() const noexcept
    {
        BOOL enabled = TRUE;
        DWORD bytes{};
        if (::WSAIoctl(value_, SIO_LOOPBACK_FAST_PATH, &enabled, sizeof(enabled),
            nullptr, 0, &bytes, nullptr, nullptr) != 0)
        {
            return native_error_code(::WSAGetLastError());
        }
        return {};
    }
}
