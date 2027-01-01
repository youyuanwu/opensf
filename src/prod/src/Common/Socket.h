// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <chrono>
#if defined(PLATFORM_UNIX)
#include <sys/socket.h>
#else
#include <winsock2.h>
#include <ws2def.h>
#endif
#include "Common/Endpoint.h"
#include "Common/ErrorCode.h"
#include "Common/macro.h"
#include <opensf/socket_handle.h>

namespace Common
{
    class FormatOptions;
    class TextWriter;

    class Sockets
    {
    public:
        static bool Startup();
        static bool IsAFSupported (AddressFamily::Enum);
        static bool IsIPv6Supported ();
        static bool IsIPv4Supported ();
    };

    class Socket
    {
        DENY_COPY(Socket)

    public:
        using Handle = opensf::os::socket_handle::handle;
        using BufferKind = opensf::os::socket_buffer;
        static constexpr Handle InvalidHandle = opensf::os::socket_handle::invalid;

        Socket() = default;
        explicit Socket(Handle handle);
        Socket ( Socket && r );
        ~Socket() ;

        ErrorCode Open(
            SocketType::Enum const & socketType,
            AddressFamily::Enum const & addressFamily = AddressFamily::InterNetwork);

        ErrorCode Shutdown(SocketShutdown::Enum how);
        ErrorCode Close(SocketShutdown::Enum how);
        bool closed() const;

        ErrorCode Bind(const Endpoint& localEP);
        ErrorCode BindListener(Endpoint const & localEP);
        ErrorCode Listen(int backlog = SOMAXCONN);

        Endpoint GetLocalEP() const;

        ErrorCode GetBufferSize(BufferKind buffer, int & bytes) const;
        ErrorCode SetBufferSize(BufferKind buffer, int bytes) const;
        ErrorCode SetNoDelay(bool enabled) const;
        ErrorCode EnableReceiveScaling() const;
        ErrorCode EnableKeepAlive(std::chrono::milliseconds idle) const;
        ErrorCode SetNonBlocking();
        ErrorCode EnableFastLoopback();

        void swap(Socket && r);
        void swap(Socket & r);

        Handle GetHandle() const;
        Handle DetachHandle();

        void WriteTo(TextWriter & w, FormatOptions const &) const;

    private:
        opensf::os::socket_handle handle_;
    }; //Socket

    inline void swap(Socket & a, Socket & b) { a.swap(b); }
};
