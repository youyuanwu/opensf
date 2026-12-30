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
            /* [out] */ DnsNodeCacheMonitor::SPtr& spCache,
            /* [in] */ KAllocator& allocator,
            /* [in] */ const DnsServiceParams& params,
            /* [in] */ IDnsTracer& tracer,
            /* [in] */ IDnsCache& dnsCache
        );

    private:
        DnsNodeCacheMonitor(
            /* [in] */ const DnsServiceParams& params,
            /* [in] */ IDnsTracer& tracer,
            /* [in] */ IDnsCache& dnsCache
        );

    public:
        bool StartMonitor(
            /* [in][optional] */ KAsyncContextBase* const parent
        );

    public:
        // IDnsCacheNotification Impl.
        virtual void OnDnsCachePut(
            /* [in] */ KString& dnsName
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
