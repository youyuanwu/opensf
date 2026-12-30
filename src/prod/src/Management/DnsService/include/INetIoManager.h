// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include "IDnsTracer.h"

#if defined(PLATFORM_UNIX)
#include <sys/socket.h>
import opensf.win32.errors;
inline constexpr auto WSA_IO_PENDING = opensf::win32::IoPending;
inline constexpr auto WSA_OPERATION_ABORTED = opensf::win32::SocketInterrupted;
#endif

namespace DNS
{
    typedef KDelegate<void(NTSTATUS)> UdpListenerCallback;
    typedef KDelegate<void(NTSTATUS, KBuffer&, ULONG)> UdpReadOpCompletedCallback;
    typedef KDelegate<void(NTSTATUS, ULONG)> UdpWriteOpCompletedCallback;

    struct ISocketAddress
    {
        K_SHARED_INTERFACE(ISocketAddress);

    public:
        virtual PVOID Address() = 0;
        virtual socklen_t Size() const = 0;
        virtual socklen_t* SizePtr() = 0;
    };

    void CreateSocketAddress(
        ISocketAddress::SPtr& spAddress,
        KAllocator& allocator
    );

    void CreateSocketAddress(
        ISocketAddress::SPtr& spAddress,
        KAllocator& allocator,
        ULONG address,
        USHORT port
    );

    struct IUdpListener
    {
        K_SHARED_INTERFACE(IUdpListener);

    public:
        virtual bool StartListener(
            KAsyncContextBase* const parent,
            USHORT& port,
            UdpListenerCallback completionCallback
        ) = 0;

        virtual bool CloseAsync(
        ) = 0;

        virtual void ReadAsync(
            KBuffer& buffer,
            ISocketAddress& addressFrom,
            UdpReadOpCompletedCallback readCallback,
            ULONG timeoutInMs
        ) = 0;

        virtual void WriteAsync(
            KBuffer& buffer,
            ULONG numberOfBytesToWrite,
            ISocketAddress& addressTo,
            UdpWriteOpCompletedCallback writeCallback
        ) = 0;
    };

    struct IUdpAsyncOp
    {
        K_SHARED_INTERFACE(IUdpAsyncOp);

    public:
        virtual void IOCP_Completion(
            ULONG status,
            ULONG bytesTransferred
        ) = 0;

        virtual KBuffer::SPtr GetBuffer() = 0;

        virtual ULONG GetBufferDataLength() = 0;

        virtual ISocketAddress::SPtr GetAddress() = 0;
    };

    struct INetIoManager
    {
        K_SHARED_INTERFACE(INetIoManager);

    public:
        virtual void StartManager(
            KAsyncContextBase* const parent
        ) = 0;

        virtual void CloseAsync() = 0;

        virtual void CreateUdpListener(
            IUdpListener::SPtr& spListener,
            bool fEnableSocketAddressReuse
        ) = 0;

#if defined(PLATFORM_UNIX)
        virtual bool RegisterSocket(
            int socket
        ) = 0;

        virtual void UnregisterSocket(
            int socket
        ) = 0;

        virtual int ReadAsync(
            int socket,
            IUdpAsyncOp& overlapOp,
            ULONG& bytesRead
        ) = 0;

        virtual int WriteAsync(
            int socket,
            KBuffer& buffer,
            ULONG count,
            ISocketAddress& address,
            IUdpAsyncOp& overlapOp,
            ULONG& bytesWritten
        ) = 0;
#endif
    };

    void CreateNetIoManager(
        INetIoManager::SPtr& spManager,
        KAllocator& allocator,
        const IDnsTracer::SPtr& spTracer,
        ULONG numberOfConcurrentQueries
    );
}


