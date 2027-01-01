// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Socket.h"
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

bool Sockets::IsIPv4Supported()
{
    return opensf::os::socket_handle::supports_family(AddressFamily::InterNetwork);
}

bool Sockets::IsIPv6Supported()
{
    return opensf::os::socket_handle::supports_family(AddressFamily::InterNetworkV6);
}

Socket::Socket(Owner owner)
    : handle_(std::move(owner))
{
    CheckHandle(InvalidHandle, handle_.get(), "handle");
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
    return ErrorCode::FromWin32Error(handle_.open(protocol, addressFamily).value());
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
    return ErrorCode::FromWin32Error(handle_.bind(*localEP.get_AsSockAddr(), localEP.AddressLength).value());
}

ErrorCode Socket::BindListener(Endpoint const & localEP)
{
    std::error_code reuseError;
    auto error = handle_.bind_listener(*localEP.get_AsSockAddr(), localEP.AddressLength, reuseError);
    if (reuseError)
    {
        Trace.WriteWarning("ListenSocket", "failed to enable SO_REUSEADDR: {0}", reuseError.value());
    }
    if (error == std::errc::address_in_use) return ErrorCodeValue::AddressAlreadyInUse;
    return ErrorCode::FromWin32Error(error.value());
}

ErrorCode Socket::Listen(int backlog)
{
    return ErrorCode::FromWin32Error(handle_.listen(backlog).value());
}

// Preserve eager Winsock startup for legacy callers. POSIX startup is a no-op.
static bool const socketsStarted = Sockets::Startup();
