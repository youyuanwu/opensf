#include "../../include/opensf/socket_handle.h"
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

import std;
import opensf.os.error;

namespace opensf::os
{
    std::error_code socket_handle::startup() noexcept { return {}; }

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

    std::error_code socket_handle::enable_fast_loopback() const noexcept
    {
        return std::make_error_code(std::errc::operation_not_supported);
    }
}
