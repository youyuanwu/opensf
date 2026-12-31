// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <cstdint>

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
            /* [out] */ UdpReadOp::SPtr& spReadOp,
            /* [in] */ KAllocator& allocator,
            /* [in] */ UdpHandle socket,
            /* [in] */ INetIoManager& netIoManager
        );

    private:
        UdpReadOp(
            /* [in] */ UdpHandle socket,
            /* [in] */ INetIoManager& netIoManager
        );

    private:
        // KAsyncContextBase Impl.
        using KAsyncContextBase::Start;

        virtual void OnStart() override;
        virtual void OnCancel() override;
        virtual void OnCompleted() override;

    private:
        void StartRead(
            /* [in][optional] */ KAsyncContextBase* const parent,
            /* [out] */ KBuffer& buffer,
            /* [out] */ ISocketAddress& address,
            /* [in] */ UdpReadOpCompletedCallback callback,
            /* [in] */ std::uint32_t timeoutInMs
        );

    private:
        // IUdpAsyncOp Impl.
        virtual void IOCP_Completion(
            /* [in] */ std::uint32_t status,
            /* [in] */ std::uint32_t bytesTransferred
        ) override;

        virtual KBuffer::SPtr GetBuffer() override { return _spBuffer; }

        virtual std::uint32_t GetBufferDataLength() override { return _bytesTransferred; }

        virtual ISocketAddress::SPtr GetAddress() override { return _spAddress; }

    private:
        void OnTimer(
            /* [in][optional] */ KAsyncContextBase* const,
            /* [in] */ KAsyncContextBase&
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
        std::uint32_t _timeoutInMs;
    };
}
