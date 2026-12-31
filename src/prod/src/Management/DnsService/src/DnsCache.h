// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <cstdint>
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
            /* [out] */ PublicNameEntry::SPtr& spNode,
            /* [in] */ KAllocator& allocator,
            /* [in] */ KString& name
        );

    private:
        PublicNameEntry(
            /* [in] */ KString& name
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
            /* [in] */ KAllocator& allocator,
            /* [in] */ std::uint32_t maxSize
        );

        ~PublicNameCache();

    public:
        bool Contains(/* [in] */ KString& name);
        void Add(/* [in] */ KString& name);
        void Remove(/* [in] */ KString& name);

    private:
        KAllocator& _allocator;
        std::uint32_t _maxSize;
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
            /* [out] */ DnsCache::SPtr& spCache,
            /* [in] */ KAllocator& allocator,
            /* [in] */ std::uint32_t maxSize
        );

    private:
        DnsCache(
            /* [in] */ std::uint32_t maxSize
        );

    public:
        virtual DnsNameType Read(
            /* [in] */ KString& dnsName,
            /* [out] */ KString::SPtr& serviceName
        ) override;

        virtual void MarkNameAsPublic(
            /* [in] */ KString& serviceName
        ) override;

        virtual void Put(
            /* [in] */ KString& dnsName,
            /* [in] */ KString& serviceName
        ) override;

        virtual void Remove(
            /* [in] */ KString& serviceName
        ) override;

        virtual bool IsServiceKnown(
            /* [in] */ KString& serviceName
        ) override;

        virtual bool IsDnsNameKnown(
            /* [in] */ KString& dnsName
        ) override;

        virtual void RegisterNotification(
            /* [in] */ IDnsCacheNotification& notification
        ) override;

        virtual void UnregisterNotification(
            /* [in] */ IDnsCacheNotification& notification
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
