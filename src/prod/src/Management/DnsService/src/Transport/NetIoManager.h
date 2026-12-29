// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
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
            NetIoManager::SPtr& spManager,
            KAllocator& allocator,
            const IDnsTracer::SPtr& spTracer,
            ULONG numberOfConcurrentQueries
        );

    private:
        NetIoManager(
            const IDnsTracer::SPtr& spTracer,
            ULONG numberOfConcurrentQueries
        );

    public:
        // INetIoManager Impl.
        virtual void StartManager(
            KAsyncContextBase* const parent
        ) override;

        virtual void CloseAsync() override;

        virtual void CreateUdpListener(
            IUdpListener::SPtr& spListener,
            bool fEnableSocketAddressReuse
        ) override;

#if defined(PLATFORM_UNIX)
        virtual bool RegisterSocket(
            int socket
        ) override;

        virtual void UnregisterSocket(
            int socket
        ) override;

        virtual int ReadAsync(
            int socket,
            IUdpAsyncOp& overlapOp,
            ULONG& bytesRead
        ) override;

        virtual int WriteAsync(
            int socket,
            KBuffer& buffer,
            ULONG count,
            ISocketAddress& address,
            IUdpAsyncOp& overlapOp,
            ULONG& bytesWritten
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
            int socket,
            IUdpAsyncOp& overlapOp,
            ULONG& bytesRead
        );

        int WriteInternal(
            int socket,
            KBuffer& buffer,
            ULONG count,
            ISocketAddress& address,
            ULONG& bytesWritten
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
        KHashTable<ULONG_PTR, Queues> _htSockets;
        std::mutex _lockSockets;
    };
}
