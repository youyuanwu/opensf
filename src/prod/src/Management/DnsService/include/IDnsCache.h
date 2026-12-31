// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <cstdint>
#include "IDnsTracer.h"

namespace DNS
{
    enum DnsNameType
    {
        DnsNameTypeUnknown = 1,
        DnsNameTypeFabric,
        DnsNameTypePublic
    };

    struct IDnsCacheNotification
    {
        K_SHARED_INTERFACE(IDnsCacheNotification);

    public:
        virtual void OnDnsCachePut(
            /* [in] */ KString& dnsName
        ) = 0;
    };

    struct IDnsCache
    {
        K_SHARED_INTERFACE(IDnsCache);

    public:
        virtual DnsNameType Read(
            /* [in] */ KString& dnsName,
            /* [out] */ KString::SPtr& serviceName
        ) = 0;

        virtual bool IsDnsNameKnown(
            /* [in] */ KString& dnsName
        ) = 0;

        virtual bool IsServiceKnown(
            /* [in] */ KString& serviceName
        ) = 0;

        virtual void MarkNameAsPublic(
            /* [in] */ KString& dnsName
        ) = 0;

        virtual void Put(
            /* [in] */ KString& dnsName,
            /* [in] */ KString& serviceName
        ) = 0;

        virtual void Remove(
            /* [in] */ KString& serviceName
        ) = 0;

        virtual void RegisterNotification(
            /* [in] */ IDnsCacheNotification& notification
        ) = 0;

        virtual void UnregisterNotification(
            /* [in] */ IDnsCacheNotification& notification
        ) = 0;
    };

    void CreateDnsCache(
        /* [out] */ IDnsCache::SPtr& spCache,
        /* [in] */ KAllocator& allocator,
        /* [in] */ std::uint32_t maxSize
    );
}
