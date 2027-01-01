// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <utility>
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
        using Owner = opensf::os::socket_handle;
        using Handle = Owner::handle;
        static constexpr Handle InvalidHandle = Owner::invalid;

        Socket() = default;
        explicit Socket(Handle handle) : Socket(Owner(handle)) {}
        explicit Socket(Owner owner);
        Socket(Socket &&) noexcept = default;
        Socket & operator=(Socket &&) noexcept = default;

        ErrorCode Open(
            SocketType::Enum const & socketType,
            AddressFamily::Enum const & addressFamily = AddressFamily::InterNetwork);

        ErrorCode Shutdown(SocketShutdown::Enum how);
        ErrorCode Close(SocketShutdown::Enum how);
        bool closed() const noexcept { return GetHandle() == InvalidHandle; }

        ErrorCode Bind(const Endpoint& localEP);
        ErrorCode BindListener(Endpoint const & localEP);
        ErrorCode Listen(int backlog = SOMAXCONN);

        Endpoint GetLocalEP() const;

        ErrorCode SetNonBlocking();
        ErrorCode EnableFastLoopback();

        void swap(Socket && r) noexcept { *this = std::move(r); }
        void swap(Socket & r) noexcept { handle_.swap(r.handle_); }

        Owner const & Native() const noexcept { return handle_; }
        Owner TakeHandle() noexcept { return std::move(handle_); }
        Handle GetHandle() const noexcept { return handle_.get(); }
        Handle DetachHandle() noexcept { return handle_.release(); }

        void WriteTo(TextWriter & w, FormatOptions const &) const;

    private:
        Owner handle_;
    }; //Socket

    inline void swap(Socket & a, Socket & b) { a.swap(b); }
};
