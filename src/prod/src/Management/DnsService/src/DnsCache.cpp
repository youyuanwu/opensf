// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "DnsTypes.h"
#include "IDnsCache.h"
#include "DnsCache.h"

import std;

using namespace DNS;

void DNS::CreateDnsCache(
    IDnsCache::SPtr& spCache,
    KAllocator& allocator,
    ULONG maxSize
)
{
    DnsCache::SPtr sp;
    DnsCache::Create(/*out*/sp, allocator, maxSize);

    spCache = sp.RawPtr();
}

/*static*/
void DnsCache::Create(
    DnsCache::SPtr& spCache,
    KAllocator& allocator,
    ULONG maxSize
)
{
    spCache = _new(TAG, allocator) DnsCache(maxSize);
    KInvariant(spCache != nullptr);
}

DnsCache::DnsCache(
    ULONG maxSize
) :
_htDnsToFabric(997, K_DefaultHashFunction, CompareKString, GetThisAllocator()),
_htFabricToDns(997, K_DefaultHashFunction, CompareKString, GetThisAllocator()),
_publicCache(GetThisAllocator(), maxSize),
_arrNotifications(GetThisAllocator())
{
}

DnsCache::~DnsCache()
{
}

void DnsCache::Remove(
    KString& serviceName
)
{
    std::lock_guard lock(_lock);

    KString::SPtr spDnsName;
    KString::SPtr spServiceName(&serviceName);
    NTSTATUS status = _htFabricToDns.Get(spServiceName, /*out*/spDnsName);
    if (status == STATUS_SUCCESS)
    {
        _htFabricToDns.Remove(spServiceName);
        _htDnsToFabric.Remove(spDnsName);
    }
}

bool DnsCache::IsDnsNameKnown(
    KString& dnsName
)
{
    std::shared_lock lock(_lock);

    KString::SPtr spKey(&dnsName);
    return !!_htDnsToFabric.ContainsKey(spKey);
}

bool DnsCache::IsServiceKnown(
    KString& serviceName
)
{
    std::shared_lock lock(_lock);

    KString::SPtr spKey(&serviceName);
    return !!_htFabricToDns.ContainsKey(spKey);
}

DnsNameType DnsCache::Read(
    KString& dnsName,
    KString::SPtr& serviceName
)
{
    {
        std::shared_lock lock(_lock);

        // Check if the name is in fabric

        KString::SPtr spKey(&dnsName);
        NTSTATUS status = _htDnsToFabric.Get(spKey, /*out*/serviceName);
        if (status == STATUS_SUCCESS)
        {
            return DnsNameTypeFabric;
        }
    }

    // Check if this is known public name
    {
        // Has to be under Exclusive lock.
        // PublicCache is LRU cache. It gets updated on cache hit.
        std::lock_guard lock(_lock);

        if (_publicCache.Contains(dnsName))
        {
            return DnsNameTypePublic;
        }
    }

    return DnsNameTypeUnknown;
}

void DnsCache::MarkNameAsPublic(
    KString& dnsName
)
{
    std::lock_guard lock(_lock);

    // Only do it if the name is NOT in the fabric dictionary
    // Service Fabric notifications take precedence, always
    KString::SPtr spKey(&dnsName);
    KString::SPtr spServiceName;
    NTSTATUS status = _htDnsToFabric.Get(spKey, /*out*/spServiceName);
    if (status == STATUS_SUCCESS)
    {
        return;
    }

    _publicCache.Add(dnsName);
}

void DnsCache::Put(
    KString& dnsName,
    KString& serviceName
)
{
    // Update cache
    {
        std::lock_guard lock(_lock);

        _publicCache.Remove(dnsName);

        KString::SPtr spDns(&dnsName);
        KString::SPtr spFabric(&serviceName);
        NTSTATUS status = _htDnsToFabric.Put(spDns, spFabric, true/*forceUpdate*/);
        if (status != STATUS_SUCCESS && status != STATUS_OBJECT_NAME_EXISTS)
        {
            KInvariant(false);
        }

        status = _htFabricToDns.Put(spFabric, spDns, true/*forceUpdate*/);
        if (status != STATUS_SUCCESS && status != STATUS_OBJECT_NAME_EXISTS)
        {
            KInvariant(false);
        }

        EnsureSize();
    }

    // Execute notifications
    {
        std::shared_lock lock(_lockNotifications);

        for (ULONG i = 0; i < _arrNotifications.Count(); i++)
        {
            _arrNotifications[i]->OnDnsCachePut(dnsName);
        }
    }
}

void DnsCache::RegisterNotification(
    IDnsCacheNotification& notification
)
{
    std::lock_guard lock(_lockNotifications);

    for (ULONG i = 0; i < _arrNotifications.Count(); i++)
    {
        if (_arrNotifications[i].RawPtr() == &notification)
        {
            return;
        }
    }
    if (STATUS_SUCCESS != _arrNotifications.Append(&notification))
    {
        KInvariant(false);
    }
}

void DnsCache::UnregisterNotification(
    IDnsCacheNotification& notification
)
{
    std::lock_guard lock(_lockNotifications);

    for (ULONG i = 0; i < _arrNotifications.Count(); i++)
    {
        if (_arrNotifications[i].RawPtr() == &notification)
        {
            _arrNotifications.Remove(i);
            return;
        }
    }
}

void DnsCache::EnsureSize()
{
    static double IncreaseFactor = 1.5;
    static double SaturationLimit = 0.6;

    double saturation = static_cast<double>(_htDnsToFabric.Count()) / static_cast<double>(_htDnsToFabric.Size());
    if (saturation > SaturationLimit)
    {
        _htDnsToFabric.Resize(static_cast<ULONG>(_htDnsToFabric.Size() * IncreaseFactor));
    }

    saturation = static_cast<double>(_htFabricToDns.Count()) / static_cast<double>(_htFabricToDns.Size());
    if (saturation > SaturationLimit)
    {
        _htFabricToDns.Resize(static_cast<ULONG>(_htFabricToDns.Size() * IncreaseFactor));
    }
}

/*static*/
void PublicNameEntry::Create(
    PublicNameEntry::SPtr& spNode,
    KAllocator& allocator,
    KString& name
)
{
    spNode = _new(TAG, allocator) PublicNameEntry(name);
    KInvariant(spNode != nullptr);
}

PublicNameEntry::PublicNameEntry(
    KString& name
) : _spName(&name)
{
}

PublicNameEntry::~PublicNameEntry()
{
}

PublicNameCache::PublicNameCache(
    KAllocator& allocator,
    ULONG maxSize
) : _allocator(allocator),
_maxSize(maxSize),
_ht(maxSize, K_DefaultHashFunction, CompareKString, allocator),
_lru(FIELD_OFFSET(PublicNameEntry, _listEntry))
{
}

PublicNameCache::~PublicNameCache()
{
    _lru.Reset();
    _ht.Clear();
}

bool PublicNameCache::Contains(KString& name)
{
    KString::SPtr spKey(&name);
    PublicNameEntry::SPtr spValue;
    NTSTATUS status = _ht.Get(spKey, /*out*/spValue);
    if (status == STATUS_SUCCESS)
    {
        _lru.Remove(spValue.RawPtr());
        _lru.InsertHead(spValue.RawPtr());
        return true;
    }

    return false;
}

void PublicNameCache::Add(KString& name)
{
    if (Contains(name))
    {
        return;
    }

    PublicNameEntry::SPtr spEntry;
    PublicNameEntry::Create(/*out*/spEntry, _allocator, name);

    KString::SPtr spKey(&name);
    NTSTATUS status = _ht.Put(spKey, spEntry, true/*forceUpdate*/);
    if (status != STATUS_SUCCESS && status != STATUS_OBJECT_NAME_EXISTS)
    {
        KInvariant(false);
    }

    _lru.InsertHead(spEntry.RawPtr());

    if (_ht.Count() > _maxSize)
    {
        PublicNameEntry* entry = _lru.RemoveTail();
        KString::SPtr spKeyRemove(&entry->Name());
        _ht.Remove(spKeyRemove);
    }
}

void PublicNameCache::Remove(KString& name)
{
    KString::SPtr spKey(&name);
    PublicNameEntry::SPtr spValue;
    NTSTATUS status = _ht.Get(spKey, /*out*/spValue);
    if (status == STATUS_SUCCESS)
    {
        _lru.Remove(spValue.RawPtr());
        _ht.Remove(spKey);
    }
}
