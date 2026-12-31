// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <cstdint>
#include <mutex>

#include <thread>

import opensf.asio;

namespace DNS
{
    using ::_delete;

    class NetIoManager :
        public KAsyncContextBase,
        public INetIoManager
    {
        K_FORCE_SHARED(NetIoManager);
        K_SHARED_INTERFACE_IMP(INetIoManager);

    public:
        static void Create(
            /* [out] */ NetIoManager::SPtr& spManager,
            /* [in] */ KAllocator& allocator,
            /* [in] */ const IDnsTracer::SPtr& spTracer,
            /* [in] */ std::uint32_t numberOfConcurrentQueries
        );

    private:
        NetIoManager(
            /* [in] */ const IDnsTracer::SPtr& spTracer,
            /* [in] */ std::uint32_t numberOfConcurrentQueries
        );

    public:
        // INetIoManager Impl.
        virtual void StartManager(
            /* [in][optional] */ KAsyncContextBase* const parent
        ) override;

        virtual void CloseAsync() override;

        virtual void CreateUdpListener(
            /* [out] */ IUdpListener::SPtr& spListener,
            /* [in] */ bool fEnableSocketAddressReuse
        ) override;

#if defined(PLATFORM_UNIX)
        virtual bool RegisterSocket(
            /* [in] */ int socket
        ) override;

        virtual void UnregisterSocket(
            /* [in] */ int socket
        ) override;

        virtual int ReadAsync(
            /* [in] */ int socket,
            /* [in] */ IUdpAsyncOp& overlapOp,
            /* [out] */ std::uint32_t& bytesRead
        ) override;

        virtual int WriteAsync(
            /* [in] */ int socket,
            /* [in] */ KBuffer& buffer,
            /* [in] */ std::uint32_t count,
            /* [in] */ ISocketAddress& address,
            /* [in] */ IUdpAsyncOp& overlapOp,
            /* [out] */ std::uint32_t& bytesWritten
        ) override;
#endif

    private:
        // KAsyncContextBase Impl.
        using KAsyncContextBase::Start;

        virtual void OnStart() override;
        virtual void OnCancel() override;
        virtual void OnCompleted() override;

    private:
        void HandleEpollEvents();
        IDnsTracer& Tracer() { return *_spTracer; }

#if defined(PLATFORM_UNIX)
        int ReadInternal(
            /* [in] */ int socket,
            /* [in] */ IUdpAsyncOp& overlapOp,
            /* [out] */ std::uint32_t& bytesRead
        );

        int WriteInternal(
            /* [in] */ int socket,
            /* [in] */ KBuffer& buffer,
            /* [in] */ std::uint32_t count,
            /* [in] */ ISocketAddress& address,
            /* [out] */ std::uint32_t& bytesWritten
        );
#endif

    private:
        asio::io_context _socketContext;
        int _efd;
        IDnsTracer::SPtr _spTracer;
        std::jthread _epollThread;

        typedef KSharedType<KQueue<IUdpAsyncOp::SPtr>> Queue;
        struct Queues
        {
            Queue::SPtr ReadQueue;
            Queue::SPtr WriteQueue;
        };
        KHashTable<std::uintptr_t, Queues> _htSockets;
        std::mutex _lockSockets;
    };
}
