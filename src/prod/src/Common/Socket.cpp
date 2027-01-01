// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Socket.h"
#include <cerrno>
#include "Common/AssertWF.h"
#include "Common/Endpoint.h"
#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "Common/Throw.h"

import std;
import opensf.common.formatting;
import opensf.common.tracing;
import opensf.os.socket;

using namespace Common;

bool Sockets::Startup()
{
    auto error = opensf::os::socket_handle::startup();
    ASSERT_IF(error, "Socket startup failed: {0}", error.value());
    return !error;
}

bool Sockets::IsAFSupported (AddressFamily::Enum af)
{
    switch (af)
    {
    case AddressFamily::InterNetwork:
        return IsIPv4Supported();

    case AddressFamily::InterNetworkV6:
        return IsIPv6Supported();

    default:
        coding_error("AddressFamily Must be InterNetwork or InterNetworkV6.");
    }
}

static bool ProbeAddressFamily(AddressFamily::Enum family)
{
    Socket probe;
    auto error = probe.Open(SocketType::Udp, family);
#ifdef PLATFORM_UNIX
    return !error.IsErrno(EAFNOSUPPORT);
#else
    return !error.IsWin32Error(WSAEAFNOSUPPORT);
#endif
}

bool Sockets::IsIPv4Supported()
{
    return ProbeAddressFamily(AddressFamily::InterNetwork);
}

bool Sockets::IsIPv6Supported()
{
    return ProbeAddressFamily(AddressFamily::InterNetworkV6);
}

Socket::Socket(Handle handle)
    : handle_(CheckHandle(InvalidHandle, handle, "handle"))
{
}

Socket::Socket(Socket && r) = default;

void Socket::swap(Socket && r)
{
    Socket replacement(std::move(r));
    swap(replacement);
}

void Socket::swap(Socket & r)
{
    handle_.swap(r.handle_);
}

Socket::~Socket() = default;

bool Socket::closed() const
{
    return InvalidHandle == GetHandle();
}

Socket::Handle Socket::GetHandle() const
{
    return handle_.get();
}

Socket::Handle Socket::DetachHandle()
{
    return handle_.release();
}

Endpoint Socket::GetLocalEP() const
{
    return Endpoint(*this);
}

void Socket::WriteTo(TextWriter & w, FormatOptions const &) const
{
    w.Write("<socket handle='{0:x}'/>", GetHandle());
}

ErrorCode Socket::Open(
    SocketType::Enum const & socketType,
    AddressFamily::Enum const & addressFamily)
{
    using opensf::os::socket_protocol;
    auto protocol = socketType == SocketType::Tcp ? socket_protocol::tcp : socket_protocol::udp;
    if (auto error = handle_.open(protocol, addressFamily)) { return ErrorCode::FromWin32Error(error.value()); }

    return ErrorCode::Success();
}

ErrorCode Socket::Shutdown(SocketShutdown::Enum how)
{
    if (how == SocketShutdown::None) { return ErrorCode::Success(); }
    return ErrorCode::FromWin32Error(handle_.shutdown(how).value());
}

ErrorCode Socket::Close(SocketShutdown::Enum how)
{
    auto error = Shutdown(how);
    if (!error.IsSuccess()) { return error; }
    return ErrorCode::FromWin32Error(handle_.close().value());
}

ErrorCode Socket::SetNonBlocking()
{
    return ErrorCode::FromWin32Error(handle_.set_non_blocking().value());
}

ErrorCode Socket::EnableFastLoopback()
{
    auto error = handle_.enable_fast_loopback();
    if (error == std::errc::operation_not_supported) { return ErrorCodeValue::NotImplemented; }
    return ErrorCode::FromWin32Error(error.value());
}

ErrorCode Socket::Bind(const Endpoint& localEP)
{
    if (::bind(GetHandle(), localEP, localEP.AddressLength) != 0)
    {
#ifdef PLATFORM_UNIX
        return ErrorCode::FromWin32Error();
#else
        return ErrorCode::FromWin32Error(::WSAGetLastError());
#endif
    }

    return ErrorCode::Success();
}

ErrorCode Socket::BindListener(Endpoint const & localEP)
{
#ifdef PLATFORM_UNIX
    auto reuse = SetSocketOption(SOL_SOCKET, SO_REUSEADDR, 1);
    if (!reuse.IsSuccess())
    {
        Trace.WriteWarning("ListenSocket", "failed to enable SO_REUSEADDR: {0}", reuse);
    }
    auto error = Bind(localEP);
    if (error.IsErrno(EADDRINUSE)) return ErrorCodeValue::AddressAlreadyInUse;
#else
    // SO_REUSEADDR permits a second listener on Windows, unlike on Linux.
    auto error = Bind(localEP);
    if (error.IsWin32Error(WSAEADDRINUSE) || error.IsWin32Error(WSAEACCES))
        return ErrorCodeValue::AddressAlreadyInUse;
#endif
    return error;
}

ErrorCode Socket::Listen(int backlog)
{
    if (::listen(GetHandle(), backlog) != 0)
    {
        return ErrorCode::FromWin32Error();
    }

    return ErrorCode::Success();
}

ErrorCode Socket::GetSocketOption(int level, int name, int& value)
{
    socklen_t optlen = sizeof(value);
    if (getsockopt(GetHandle(), level, name, (char*)(&value), &optlen) != 0)
    {
        return ErrorCode::FromWin32Error();
    }

    return ErrorCode::Success();
}

ErrorCode Socket::SetSocketOption(int level, int name, const char * optVal, int optLen)
{
    if (::setsockopt(GetHandle(), level, name, optVal, optLen) != 0)
    {
        return ErrorCode::FromWin32Error();
    }

    return ErrorCode::Success();
}

ErrorCode Socket::SetSocketOption(int level, int name, int value)
{
    return SetSocketOption(level, name, reinterpret_cast<const char*>(&value), sizeof(value));
}

#ifndef PLATFORM_UNIX
static bool wsockStarted = Sockets::Startup();
#endif
