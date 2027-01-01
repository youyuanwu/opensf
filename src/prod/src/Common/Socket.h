// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#if defined(PLATFORM_UNIX)
#include <sys/socket.h>
#else
#include <sal.h>
#include <winsock2.h>
#include <mswsock.h>
#include <synchapi.h>
#include <ws2def.h>
#include "Common/IoBuffers.h"
#endif
#include "Common/Endpoint.h"
#include "Common/ErrorCode.h"
#include "Common/macro.h"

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
#if defined(PLATFORM_UNIX)
        using Handle = int;
        static constexpr Handle InvalidHandle = -1;
#else
        using Handle = SOCKET;
        static constexpr Handle InvalidHandle = INVALID_SOCKET;
#endif
        enum { ADDRESS_LENGTH = sizeof(sockaddr_storage) + 16 };
        enum { MIN_ACCEPTEX_BUFFER_SIZE = 2 * ADDRESS_LENGTH };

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
        ErrorCode Listen(int backlog = SOMAXCONN);

        Endpoint GetLocalEP() const;

        ErrorCode GetSocketOption(int level, int name, int& value);
        ErrorCode SetSocketOption(int level, int name, int value);
        ErrorCode SetSocketOption(int level, int name, const char * optVal, int optLen);

        ErrorCode SetNonBlocking();
        ErrorCode EnableFastLoopback();

        void swap(Socket && r);
        void swap(Socket & r);

        Handle GetHandle() const;
        Handle DetachHandle();

        void WriteTo(TextWriter & w, FormatOptions const &) const;

    private:
        Handle handle_ = InvalidHandle;

#ifndef PLATFORM_UNIX
    public:
        ErrorCode AcceptEx(
            Socket const & acceptSocket,
            PVOID lpOutputBuffer,
            DWORD dwReceiveDataLength,
            __in   LPDWORD lpdwBytesReceived,
            __in   LPOVERLAPPED lpOverlapped
            );

        void GetAcceptExSockaddrs(
            PVOID lpOutputBuffer,
            DWORD dwReceiveDataLength,
            SOCKET_ADDRESS & local,
            SOCKET_ADDRESS & remote);

        ErrorCode ConnectEx(
            Endpoint remoteEP,
            __in_opt  PVOID lpSendBuffer,
            __in      DWORD dwSendDataLength,
            __out     LPDWORD lpdwBytesSent,
            __in      LPOVERLAPPED lpOverlapped);

        ErrorCode DisconnectEx(__in LPOVERLAPPED lpOverlapped);
        ErrorCode AsyncReceive(BufferSequence_t const & b, __in LPWSAOVERLAPPED lpOverlapped);
        ErrorCode AsyncSend(ConstBufferSequence_t const & b, __in LPWSAOVERLAPPED lpOverlapped);

        void InitExtensionFunctions();

    private:
        LPFN_ACCEPTEX AcceptEx_ = nullptr;
        LPFN_GETACCEPTEXSOCKADDRS GetAcceptExSockaddrs_ = nullptr;
        LPFN_CONNECTEX ConnectEx_ = nullptr;
        LPFN_DISCONNECTEX DisconnectEx_ = nullptr;
#endif
    }; //Socket

    inline void swap(Socket & a, Socket & b) { a.swap(b); }
};
