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
    typedef KDelegate<void(/* [in] */ NTSTATUS)> UdpListenerCallback;
    typedef KDelegate<void(/* [in] */ NTSTATUS, /* [in] */ KBuffer&, /* [in] */ ULONG)> UdpReadOpCompletedCallback;
    typedef KDelegate<void(/* [in] */ NTSTATUS, /* [in] */ ULONG)> UdpWriteOpCompletedCallback;

    struct ISocketAddress
    {
        K_SHARED_INTERFACE(ISocketAddress);

    public:
        virtual PVOID Address() = 0;
        virtual socklen_t Size() const = 0;
        virtual socklen_t* SizePtr() = 0;
    };

    void CreateSocketAddress(
        /* [out] */ ISocketAddress::SPtr& spAddress,
        /* [in] */ KAllocator& allocator
    );

    void CreateSocketAddress(
        /* [out] */ ISocketAddress::SPtr& spAddress,
        /* [in] */ KAllocator& allocator,
        /* [in] */ ULONG address,
        /* [in] */ USHORT port
    );

    struct IUdpListener
    {
        K_SHARED_INTERFACE(IUdpListener);

    public:
        virtual bool StartListener(
            /* [in][optional] */ KAsyncContextBase* const parent,
            /* [in][out] */ USHORT& port,
            /* [in] */ UdpListenerCallback completionCallback
        ) = 0;

        virtual bool CloseAsync(
        ) = 0;

        virtual void ReadAsync(
            /* [out] */ KBuffer& buffer,
            /* [out] */ ISocketAddress& addressFrom,
            /* [in] */ UdpReadOpCompletedCallback readCallback,
            /* [in] */ ULONG timeoutInMs
        ) = 0;

        virtual void WriteAsync(
            /* [in] */ KBuffer& buffer,
            /* [in] */ ULONG numberOfBytesToWrite,
            /* [in] */ ISocketAddress& addressTo,
            /* [in] */ UdpWriteOpCompletedCallback writeCallback
        ) = 0;
    };

    struct IUdpAsyncOp
    {
        K_SHARED_INTERFACE(IUdpAsyncOp);

    public:
        virtual void IOCP_Completion(
            /* [in] */ ULONG status,
            /* [in] */ ULONG bytesTransferred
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
            /* [in][optional] */ KAsyncContextBase* const parent
        ) = 0;

        virtual void CloseAsync() = 0;

        virtual void CreateUdpListener(
            /* [out] */ IUdpListener::SPtr& spListener,
            /* [in] */ bool fEnableSocketAddressReuse
        ) = 0;

#if defined(PLATFORM_UNIX)
        virtual bool RegisterSocket(
            /* [in] */ int socket
        ) = 0;

        virtual void UnregisterSocket(
            /* [in] */ int socket
        ) = 0;

        virtual int ReadAsync(
            /* [in] */ int socket,
            /* [in] */ IUdpAsyncOp& overlapOp,
            /* [out] */ ULONG& bytesRead
        ) = 0;

        virtual int WriteAsync(
            /* [in] */ int socket,
            /* [in] */ KBuffer& buffer,
            /* [in] */ ULONG count,
            /* [in] */ ISocketAddress& address,
            /* [in] */ IUdpAsyncOp& overlapOp,
            /* [out] */ ULONG& bytesWritten
        ) = 0;
#endif
    };

    void CreateNetIoManager(
        /* [out] */ INetIoManager::SPtr& spManager,
        /* [in] */ KAllocator& allocator,
        /* [in] */ const IDnsTracer::SPtr& spTracer,
        /* [in] */ ULONG numberOfConcurrentQueries
    );
}


