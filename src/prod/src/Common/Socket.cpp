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
#ifndef PLATFORM_UNIX
    InitExtensionFunctions();
#endif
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
#ifndef PLATFORM_UNIX
    std::swap(AcceptEx_, r.AcceptEx_);
    std::swap(GetAcceptExSockaddrs_, r.GetAcceptExSockaddrs_);
    std::swap(ConnectEx_, r.ConnectEx_);
    std::swap(DisconnectEx_, r.DisconnectEx_);
#endif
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

#ifndef PLATFORM_UNIX
    InitExtensionFunctions();
#endif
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
        return ErrorCode::FromWin32Error();
    }

    return ErrorCode::Success();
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

ErrorCode Socket::AsyncReceive(BufferSequence_t const & b, __in LPWSAOVERLAPPED lpOverlapped)
{
    DWORD flags = 0;
    DWORD bytesTransferred = 0;

    int result = WSARecv(GetHandle(), b.GetWSABUFs(), b.GetBufCount(),
        &bytesTransferred,
        &flags,
        lpOverlapped,
        nullptr); // completion callback

    if (result)
        return ErrorCode::FromWin32Error(::WSAGetLastError());

    return ErrorCode::Success();
}

ErrorCode Socket::AsyncSend(ConstBufferSequence_t const & b, __in LPWSAOVERLAPPED lpOverlapped)
{
    DWORD bytesTransferred = 0;

    int result = WSASend(GetHandle(), b.GetWSABUFs(), b.GetBufCount(),
        &bytesTransferred,
        0, // flags
        lpOverlapped,
        nullptr); // completion callback

    if (result)
        return ErrorCode::FromWin32Error(::WSAGetLastError());

    return ErrorCode::Success();
}

static void InitExtensionFunction(SOCKET socket, PVOID lpfn, GUID const & guid)
{
    DWORD bytes;
    ASSERT_IF(
        WSAIoctl(
            socket, 
            SIO_GET_EXTENSION_FUNCTION_POINTER,
            const_cast<GUID*>(&guid), sizeof(guid),
            lpfn, sizeof(lpfn), &bytes, NULL, NULL) != 0,
        "Failed to get extension function pointer");
}

static GUID WSAGUID_ACCEPTEX = WSAID_ACCEPTEX;
static GUID WSAGUID_GETACCEPTEXSOCKADDRS = WSAID_GETACCEPTEXSOCKADDRS;
static GUID WSAGUID_CONNECTEX = WSAID_CONNECTEX;
static GUID WSAGUID_DISCONNECTEX = WSAID_DISCONNECTEX;

void Socket::InitExtensionFunctions()
{
    InitExtensionFunction(GetHandle(), &AcceptEx_, WSAGUID_ACCEPTEX);
    InitExtensionFunction(GetHandle(), &GetAcceptExSockaddrs_, WSAGUID_GETACCEPTEXSOCKADDRS);
    InitExtensionFunction(GetHandle(), &ConnectEx_, WSAGUID_CONNECTEX);
    InitExtensionFunction(GetHandle(), &DisconnectEx_, WSAGUID_DISCONNECTEX);
}

ErrorCode Socket::AcceptEx(
    Socket const & acceptSocket,
    PVOID lpOutputBuffer,
    DWORD dwReceiveDataLength,
    __in   LPDWORD lpdwBytesReceived,
    __in   LPOVERLAPPED lpOverlapped
    )
{
    ASSERT_IF(dwReceiveDataLength < MIN_ACCEPTEX_BUFFER_SIZE, "see AcceptEx in msdn");
    ASSERT_IF(AcceptEx_ == nullptr, "AcceptEx extension is not available");

    if (AcceptEx_(GetHandle(), acceptSocket.GetHandle(),
        lpOutputBuffer, dwReceiveDataLength - MIN_ACCEPTEX_BUFFER_SIZE,
        ADDRESS_LENGTH, ADDRESS_LENGTH,
        lpdwBytesReceived,
        lpOverlapped) )
    {
        return ErrorCode::Success();
    }

    return ErrorCode::FromWin32Error(::WSAGetLastError());
}

void Socket::GetAcceptExSockaddrs(
    PVOID lpOutputBuffer,
    DWORD dwReceiveDataLength,
    SOCKET_ADDRESS & local,
    SOCKET_ADDRESS & remote)
{
    ASSERT_IF( GetAcceptExSockaddrs_ == nullptr , "GetAcceptExSockaddrs not availalbe");

    GetAcceptExSockaddrs_(
        lpOutputBuffer,
        dwReceiveDataLength - MIN_ACCEPTEX_BUFFER_SIZE,
        ADDRESS_LENGTH,
        ADDRESS_LENGTH,
        &local.lpSockaddr,
        &local.iSockaddrLength,
        &remote.lpSockaddr,
        &remote.iSockaddrLength);
}

ErrorCode Socket::ConnectEx(
    Endpoint remoteEP,
    __in_opt  PVOID lpSendBuffer,
    __in      DWORD dwSendDataLength,
    __out     LPDWORD lpdwBytesSent,
    __in      LPOVERLAPPED lpOverlapped)
{
    ASSERT_IF(ConnectEx_ == nullptr , "ConnextEx is not available");

    if(ConnectEx_(
        GetHandle(),
        remoteEP.get_AsSockAddr(),
        remoteEP.get_AddressLength(),
        lpSendBuffer,
        dwSendDataLength,
        lpdwBytesSent,
        lpOverlapped))
    {
        return ErrorCode();
    }

    return ErrorCode::FromWin32Error(::WSAGetLastError());
}

ErrorCode Socket::DisconnectEx(__in LPOVERLAPPED lpOverlapped)
{
    if (this->DisconnectEx_(GetHandle(), lpOverlapped, 0, 0))
    {
        return ErrorCode::Success();
    }

    return ErrorCode::FromWin32Error(::WSAGetLastError());
}

#endif
