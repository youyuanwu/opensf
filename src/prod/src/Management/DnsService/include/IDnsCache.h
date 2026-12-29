// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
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
            KString& dnsName
        ) = 0;
    };

    struct IDnsCache
    {
        K_SHARED_INTERFACE(IDnsCache);

    public:
        virtual DnsNameType Read(
            KString& dnsName,
            KString::SPtr& serviceName
        ) = 0;

        virtual bool IsDnsNameKnown(
            KString& dnsName
        ) = 0;

        virtual bool IsServiceKnown(
            KString& serviceName
        ) = 0;

        virtual void MarkNameAsPublic(
            KString& dnsName
        ) = 0;

        virtual void Put(
            KString& dnsName,
            KString& serviceName
        ) = 0;

        virtual void Remove(
            KString& serviceName
        ) = 0;

        virtual void RegisterNotification(
            IDnsCacheNotification& notification
        ) = 0;

        virtual void UnregisterNotification(
            IDnsCacheNotification& notification
        ) = 0;
    };

    void CreateDnsCache(
        IDnsCache::SPtr& spCache,
        KAllocator& allocator,
        ULONG maxSize
    );
}
