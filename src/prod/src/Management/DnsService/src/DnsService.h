// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <mutex>
#include "DnsHealthMonitor.h"
#include "DnsNodeCacheMonitor.h"

namespace DNS
{
    using ::_delete;

    class DnsService :
        public KAsyncContextBase,
        public IDnsService
    {
        K_FORCE_SHARED(DnsService);
        K_SHARED_INTERFACE_IMP(IDnsService);

    public:
        static void Create(
            DnsService::SPtr& spDnsService,
            KAllocator& allocator,
            const IDnsTracer::SPtr& spTracer,
            const IDnsParser::SPtr& spDnsParser,
            const INetIoManager::SPtr& spNetIoManager,
            const IFabricResolve::SPtr& spFabricResolve,
            const IDnsCache::SPtr& spDnsCache,
            IFabricStatelessServicePartition2& fabricHealth,
            const DnsServiceParams& params
        );

    private:
        DnsService(
            const IDnsTracer::SPtr& spTracer,
            const IDnsParser::SPtr& spDnsParser,
            const INetIoManager::SPtr& spNetIoManager,
            const IFabricResolve::SPtr& spFabricResolve,
            const IDnsCache::SPtr& spDnsCache,
            IFabricStatelessServicePartition2& fabricHealth,
            const DnsServiceParams& params
        );

    public:
        // IDnsService Impl.
        virtual bool Open(
            USHORT& port,
            DnsServiceCallback callback
        );

        virtual void CloseAsync();

    private:
        // KAsyncContextBase Impl.
        using KAsyncContextBase::Start;

        virtual void OnStart() override;
        virtual void OnCancel() override;
        virtual void OnCompleted() override;

    private:
        void OnUdpListenerClosed(
            NTSTATUS status
        );

        void OnExchangeOpCompleted(
            KAsyncContextBase* const parent,
            KAsyncContextBase& instance
        );

        void OnOpenCompleted(
            KAsyncContextBase* const parent,
            KAsyncServiceBase& instance,
            NTSTATUS status
        );

        void OnCloseCompleted(
            KAsyncContextBase* const parent,
            KAsyncServiceBase& instance,
            NTSTATUS status
        );

    private:
        void StartExchangeOps();

        IDnsTracer& Tracer() { return *_spTracer; }

    private:
        IDnsTracer::SPtr _spTracer;
        IDnsParser::SPtr _spDnsParser;
        INetIoManager::SPtr _spNetIoManager;
        IUdpListener::SPtr _spUdpListener;
        IFabricResolve::SPtr _spFabricResolve;
        INetworkParams::SPtr _spNetworkParams;
        DnsServiceParams _params;
        IDnsCache::SPtr _spDnsCache;
        ComPointer<IFabricStatelessServicePartition2> _spFabricHealth;
        DnsHealthMonitor::SPtr _spHealthMonitor;
        DnsNodeCacheMonitor::SPtr _spCacheMonitor;

        bool _fActive;
        std::mutex _lockExchangeOp;
        USHORT _port;
        KArray<DnsExchangeOp::SPtr> _arrOps;

        DnsServiceCallback _completionCallback;
    };
}
