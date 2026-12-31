// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <cstdint>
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
            /* [out] */ DnsService::SPtr& spDnsService,
            /* [in] */ KAllocator& allocator,
            /* [in] */ const IDnsTracer::SPtr& spTracer,
            /* [in] */ const IDnsParser::SPtr& spDnsParser,
            /* [in] */ const INetIoManager::SPtr& spNetIoManager,
            /* [in] */ const IFabricResolve::SPtr& spFabricResolve,
            /* [in] */ const IDnsCache::SPtr& spDnsCache,
            /* [in] */ IFabricStatelessServicePartition2& fabricHealth,
            /* [in] */ const DnsServiceParams& params
        );

    private:
        DnsService(
            /* [in] */ const IDnsTracer::SPtr& spTracer,
            /* [in] */ const IDnsParser::SPtr& spDnsParser,
            /* [in] */ const INetIoManager::SPtr& spNetIoManager,
            /* [in] */ const IFabricResolve::SPtr& spFabricResolve,
            /* [in] */ const IDnsCache::SPtr& spDnsCache,
            /* [in] */ IFabricStatelessServicePartition2& fabricHealth,
            /* [in] */ const DnsServiceParams& params
        );

    public:
        // IDnsService Impl.
        virtual bool Open(
            /* [in][out] */ std::uint16_t& port,
            /* [in] */ DnsServiceCallback callback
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
            /* [in] */ NTSTATUS status
        );

        void OnExchangeOpCompleted(
            /* [in][optional] */ KAsyncContextBase* const parent,
            /* [in] */ KAsyncContextBase& instance
        );

        void OnOpenCompleted(
            /* [in][optional] */ KAsyncContextBase* const parent,
            /* [in] */ KAsyncServiceBase& instance,
            /* [in] */ NTSTATUS status
        );

        void OnCloseCompleted(
            /* [in][optional] */ KAsyncContextBase* const parent,
            /* [in] */ KAsyncServiceBase& instance,
            /* [in] */ NTSTATUS status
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
        std::uint16_t _port;
        KArray<DnsExchangeOp::SPtr> _arrOps;

        DnsServiceCallback _completionCallback;
    };
}
