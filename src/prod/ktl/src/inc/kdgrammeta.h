// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.

#pragma once

#include <algorithm>
#include <vector>

class KDatagramMetadata : public KObject<KDatagramMetadata>, public KShared<KDatagramMetadata>
{
    K_DENY_COPY(KDatagramMetadata);
    KDatagramMetadata() = default;

    struct MetadataItem
    {
        ULONG id;
        KVariant data;
    };

    // GetAt enumerates in insertion order, including after replacement.
    std::vector<MetadataItem> _items;

public:
    using SPtr = KSharedPtr<KDatagramMetadata>;
    using UPtr = KUniquePtr<KDatagramMetadata>;

    static NTSTATUS Create(KAllocator& allocator, SPtr& result)
    {
        result = _new(KTL_TAG_DGRAMMETA, allocator) KDatagramMetadata();
        return result ? STATUS_SUCCESS : STATUS_INSUFFICIENT_RESOURCES;
    }

    ULONG Count() const { return static_cast<ULONG>(_items.size()); }
    void Clear() { _items.clear(); }

    BOOLEAN RemoveById(ULONG id)
    {
        auto item = std::ranges::find(_items, id, &MetadataItem::id);
        if (item == _items.end()) { return FALSE; }
        _items.erase(item);
        return TRUE;
    }

    NTSTATUS Set(ULONG id, KVariant const& data)
    {
        auto item = std::ranges::find(_items, id, &MetadataItem::id);
        if (item != _items.end()) { item->data = data; }
        else
        {
            try { _items.push_back({id, data}); }
            catch (std::bad_alloc const&) { return STATUS_INSUFFICIENT_RESOURCES; }
        }
        return STATUS_SUCCESS;
    }

    NTSTATUS Get(ULONG id, KVariant& data) const
    {
        auto item = std::ranges::find(_items, id, &MetadataItem::id);
        if (item == _items.end()) { return STATUS_OBJECT_NAME_NOT_FOUND; }
        data = item->data;
        return STATUS_SUCCESS;
    }

    BOOLEAN GetAt(ULONG index, ULONG& id, KVariant& data) const
    {
        if (index >= _items.size()) { return FALSE; }
        id = _items[index].id;
        data = _items[index].data;
        return TRUE;
    }
};
