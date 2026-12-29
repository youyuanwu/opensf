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
        std::uint32_t id;
        KVariant data;
    };

    // GetAt enumerates in insertion order, including after replacement.
    std::vector<MetadataItem> _items;

public:
    using SPtr = KSharedPtr<KDatagramMetadata>;
    using UPtr = KUniquePtr<KDatagramMetadata>;

    static ktl::StatusCode Create(KAllocator& allocator, SPtr& result)
    {
        result = _new(KTL_TAG_DGRAMMETA, allocator) KDatagramMetadata();
        return result ? ktl::status::success : ktl::status::insufficient_resources;
    }

    std::uint32_t Count() const { return static_cast<std::uint32_t>(_items.size()); }
    void Clear() { _items.clear(); }

    std::uint8_t RemoveById(std::uint32_t id)
    {
        auto item = std::ranges::find(_items, id, &MetadataItem::id);
        if (item == _items.end()) { return false; }
        _items.erase(item);
        return true;
    }

    ktl::StatusCode Set(std::uint32_t id, KVariant const& data)
    {
        auto item = std::ranges::find(_items, id, &MetadataItem::id);
        if (item != _items.end()) { item->data = data; }
        else
        {
            try { _items.push_back({id, data}); }
            catch (std::bad_alloc const&) { return ktl::status::insufficient_resources; }
        }
        return ktl::status::success;
    }

    ktl::StatusCode Get(std::uint32_t id, KVariant& data) const
    {
        auto item = std::ranges::find(_items, id, &MetadataItem::id);
        if (item == _items.end()) { return ktl::status::object_name_not_found; }
        data = item->data;
        return ktl::status::success;
    }

    std::uint8_t GetAt(std::uint32_t index, std::uint32_t& id, KVariant& data) const
    {
        if (index >= _items.size()) { return false; }
        id = _items[index].id;
        data = _items[index].data;
        return true;
    }
};
