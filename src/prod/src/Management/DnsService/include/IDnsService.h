// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <cstdint>
#include "IDnsTracer.h"

namespace DNS
{
    typedef KDelegate<void(/* [in] */ NTSTATUS)> DnsServiceCallback;

    struct IDnsService
    {
        K_SHARED_INTERFACE(IDnsService);

    public:
        virtual bool Open(
            /* [in][out] */ std::uint16_t& port,
            /* [in] */ DnsServiceCallback callback
        ) = 0;

        virtual void CloseAsync() = 0;
    };

    struct DnsServiceParams
    {
        DnsServiceParams() :
            Port(53),
            SetAsPreferredDns(true),
            TimeToLiveInSeconds(1),
            NDots(1),
            IsRecursiveQueryEnabled(true),
            FabricQueryTimeoutInSeconds(5),
            RecursiveQueryTimeoutInSeconds(5),
            NodeDnsCacheHealthCheckIntervalInSeconds(5),
            NumberOfConcurrentQueries(1),
            MaxMessageSizeInKB(8),
            MaxCacheSize(5000),
            AllowMultipleListeners(false),
            EnablePartitionedQuery(false),
            EnableOnCloseTimeout(true),
            OnCloseTimeoutInSeconds(60)
        {
        }

        std::uint16_t Port;
        bool SetAsPreferredDns;             // Set DnsService as preferred DNS server on the node
        std::uint32_t TimeToLiveInSeconds;          // TTL of the answer record
        std::uint32_t NDots;                        // Absolute query must have at least 'NDots' number of dots. Otherwise it is treated as unqualified query and DNS suffixes are appended.
        bool IsRecursiveQueryEnabled;       // TRUE if query needs to be forwarded to public DNS
        std::uint32_t NodeDnsCacheHealthCheckIntervalInSeconds; // Checks node DNS cache for incorrect entries and flushes them. Disabled when set to zero.
        std::uint32_t FabricQueryTimeoutInSeconds;
        std::uint32_t RecursiveQueryTimeoutInSeconds;
        std::uint32_t NumberOfConcurrentQueries;
        std::uint32_t MaxMessageSizeInKB;
        std::uint32_t MaxCacheSize;
        bool AllowMultipleListeners;      // Set socket SO_REUSEADDR flag.
        KString::SPtr PartitionPrefix;
        KString::SPtr PartitionSuffix;
        bool EnablePartitionedQuery;
        bool EnableOnCloseTimeout;
        std::uint32_t OnCloseTimeoutInSeconds;
    };

    void CreateDnsService(
        /* [out] */ IDnsService::SPtr& spDnsService,
        /* [in] */ KAllocator& allocator,
        /* [in] */ const IDnsTracer::SPtr& spTracer,
        /* [in] */ const IDnsParser::SPtr& spDnsParser,
        /* [in] */ const INetIoManager::SPtr& spNetIoManager,
        /* [in] */ const IFabricResolve::SPtr& spFabricResolve,
        /* [in] */ const IDnsCache::SPtr& spDnsCache,
        /* [in] */ IFabricStatelessServicePartition2& fabricHealth,
        /* [in] */ const DnsServiceParams& params
    );
}
