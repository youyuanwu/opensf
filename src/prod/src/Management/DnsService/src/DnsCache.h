// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <shared_mutex>

namespace DNS
{
    using ::_delete;

    class PublicNameEntry :
        public KShared<PublicNameEntry>
    {
        K_FORCE_SHARED(PublicNameEntry);
    public:
        static void Create(
            PublicNameEntry::SPtr& spNode,
            KAllocator& allocator,
            KString& name
        );

    private:
        PublicNameEntry(
            KString& name
        );

    public:
        KString& Name() { return *_spName; }

    private:
        KString::SPtr _spName;

    public:
        KListEntry _listEntry;
    };

    class PublicNameCache
    {
        K_DENY_COPY(PublicNameCache);

    public:
        PublicNameCache(
            KAllocator& allocator,
            ULONG maxSize
        );

        ~PublicNameCache();

    public:
        bool Contains(KString& name);
        void Add(KString& name);
        void Remove(KString& name);

    private:
        KAllocator& _allocator;
        ULONG _maxSize;
        KNodeList<PublicNameEntry> _lru;
        KHashTable<KString::SPtr, PublicNameEntry::SPtr> _ht;
    };

    class DnsCache :
        public KShared<DnsCache>,
        public IDnsCache
    {
        K_FORCE_SHARED(DnsCache);
        K_SHARED_INTERFACE_IMP(IDnsCache);

    public:
        static void Create(
            DnsCache::SPtr& spCache,
            KAllocator& allocator,
            ULONG maxSize
        );

    private:
        DnsCache(
            ULONG maxSize
        );

    public:
        virtual DnsNameType Read(
            KString& dnsName,
            KString::SPtr& serviceName
        ) override;

        virtual void MarkNameAsPublic(
            KString& serviceName
        ) override;

        virtual void Put(
            KString& dnsName,
            KString& serviceName
        ) override;

        virtual void Remove(
            KString& serviceName
        ) override;

        virtual bool IsServiceKnown(
            KString& serviceName
        ) override;

        virtual bool IsDnsNameKnown(
            KString& dnsName
        ) override;

        virtual void RegisterNotification(
            IDnsCacheNotification& notification
        ) override;

        virtual void UnregisterNotification(
            IDnsCacheNotification& notification
        ) override;

    private:
        void EnsureSize();

    private:
        std::shared_mutex _lock;
        PublicNameCache _publicCache;
        KHashTable<KString::SPtr, KString::SPtr> _htDnsToFabric;
        KHashTable<KString::SPtr, KString::SPtr> _htFabricToDns;

        std::shared_mutex _lockNotifications;
        KArray<IDnsCacheNotification::SPtr> _arrNotifications;
    };
}
