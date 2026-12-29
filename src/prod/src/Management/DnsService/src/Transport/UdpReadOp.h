// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "UdpOverlap.h"

namespace DNS
{
    using ::_delete;

    class UdpReadOp :
        public KAsyncContextBase,
        public IUdpAsyncOp
    {
        friend class UdpListener;

        K_FORCE_SHARED(UdpReadOp);
        K_SHARED_INTERFACE_IMP(IUdpAsyncOp);

    private:
        static void Create(
            UdpReadOp::SPtr& spReadOp,
            KAllocator& allocator,
            UdpHandle socket,
            INetIoManager& netIoManager
        );

    private:
        UdpReadOp(
            UdpHandle socket,
            INetIoManager& netIoManager
        );

    private:
        // KAsyncContextBase Impl.
        using KAsyncContextBase::Start;

        virtual void OnStart() override;
        virtual void OnCancel() override;
        virtual void OnCompleted() override;

    private:
        void StartRead(
            KAsyncContextBase* const parent,
            KBuffer& buffer,
            ISocketAddress& address,
            UdpReadOpCompletedCallback callback,
            ULONG timeoutInMs
        );

    private:
        // IUdpAsyncOp Impl.
        virtual void IOCP_Completion(
            ULONG status,
            ULONG bytesTransferred
        ) override;

        virtual KBuffer::SPtr GetBuffer() override { return _spBuffer; }

        virtual ULONG GetBufferDataLength() override { return _bytesTransferred; }

        virtual ISocketAddress::SPtr GetAddress() override { return _spAddress; }

    private:
        void OnTimer(
            KAsyncContextBase* const,
            KAsyncContextBase&
        );

    private:
        UdpHandle _socket;
        INetIoManager& _netIoManager;
        ISocketAddress::SPtr _spAddress;
        KBuffer::SPtr _spBuffer;
        ULONG _bytesTransferred;
        UdpReadOpCompletedCallback _callback;
#if !defined(PLATFORM_UNIX)
        UDP_OVERLAPPED _olap{this};
        WSABUF _wsaBuf{};
#endif
        KTimer::SPtr _spTimer;
        DWORD _flags;
        ULONG _timeoutInMs;
    };
}
