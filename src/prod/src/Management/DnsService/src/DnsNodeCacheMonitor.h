// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace DNS
{
    using ::_delete;

    class DnsNodeCacheMonitor :
        public KAsyncContextBase,
        public IDnsCacheNotification
    {
        K_FORCE_SHARED(DnsNodeCacheMonitor);
        K_SHARED_INTERFACE_IMP(IDnsCacheNotification);

    public:
        static void Create(
            DnsNodeCacheMonitor::SPtr& spCache,
            KAllocator& allocator,
            const DnsServiceParams& params,
            IDnsTracer& tracer,
            IDnsCache& dnsCache
        );

    private:
        DnsNodeCacheMonitor(
            const DnsServiceParams& params,
            IDnsTracer& tracer,
            IDnsCache& dnsCache
        );

    public:
        bool StartMonitor(
            KAsyncContextBase* const parent
        );

    public:
        // IDnsCacheNotification Impl.
        virtual void OnDnsCachePut(
            KString& dnsName
        ) override;

    private:
        // KAsyncContextBase Impl.
        using KAsyncContextBase::Start;

        virtual void OnStart() override;
        virtual void OnCancel() override;

    private:
        bool FlushCache();

    private:
        const DnsServiceParams& _params;
        IDnsTracer& _tracer;
        IDnsCache& _cache;

#if !defined(PLATFORM_UNIX)
        KLocalString<MAX_PATH> _strHostsFilePath;
#endif
    };
}
