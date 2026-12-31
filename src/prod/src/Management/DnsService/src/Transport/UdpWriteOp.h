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

    class UdpWriteOp :
        public KAsyncContextBase,
        public IUdpAsyncOp
    {
        friend class UdpListener;

        K_FORCE_SHARED(UdpWriteOp);
        K_SHARED_INTERFACE_IMP(IUdpAsyncOp);

    private:
        static void Create(
            /* [out] */ UdpWriteOp::SPtr& spWriteOp,
            /* [in] */ KAllocator& allocator,
            /* [in] */ UdpHandle socket,
            /* [in] */ INetIoManager& netIoManager
        );

    private:
        UdpWriteOp(
            /* [in] */ UdpHandle socket,
            /* [in] */ INetIoManager& netIoManager
        );

    private:
        // KAsyncContextBase Impl.
        using KAsyncContextBase::Start;

        virtual void OnStart() override;
        virtual void OnCompleted() override;

    public:
        void StartWrite(
            /* [in][optional] */ KAsyncContextBase* const parent,
            /* [in] */ KBuffer& buffer,
            /* [in] */ std::uint32_t numberOfBytesToWrite,
            /* [in] */ ISocketAddress& address,
            /* [in] */ UdpWriteOpCompletedCallback callback
        );

    private:
        // IUdpAsyncOp Impl.
        virtual void IOCP_Completion(
            /* [in] */ std::uint32_t status,
            /* [in] */ std::uint32_t bytesTransferred
        ) override;

        virtual KBuffer::SPtr GetBuffer() override { return _spBuffer; }

        virtual std::uint32_t GetBufferDataLength() override { return _numberOfBytesToWrite; }

        virtual ISocketAddress::SPtr GetAddress() override { return _spAddress; }

    private:
        UdpHandle _socket;
        INetIoManager& _netIoManager;
        ISocketAddress::SPtr _spAddress;
        KBuffer::SPtr _spBuffer;
        std::uint32_t _numberOfBytesToWrite;
        ULONG _bytesTransferred;
        UdpWriteOpCompletedCallback _callback;
#if !defined(PLATFORM_UNIX)
        UDP_OVERLAPPED _olap{this};
        WSABUF _wsaBuf{};
#endif
    };
}
