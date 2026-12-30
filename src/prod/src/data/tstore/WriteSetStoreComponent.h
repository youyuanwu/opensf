// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.

#pragma once

#include <algorithm>
#include <unordered_map>
#include <vector>

#define WRITESETSTORECOMPONENT_TAG 'csSW'

namespace Data::TStore
{
    template <typename TKey, typename TValue>
    class WriteSetStoreComponent :
        public KObject<WriteSetStoreComponent<TKey, TValue>>,
        public KShared<WriteSetStoreComponent<TKey, TValue>>
    {
        K_FORCE_SHARED(WriteSetStoreComponent);

    public:
        using HashFunctionType = KDelegate<std::uint32_t(TKey const&)>;
        using Item = VersionedItem<TValue>;

        static ktl::StatusCode Create(/* [in] */ HashFunctionType hash, /* [in] */ IComparer<TKey>& comparer, /* [in] */ KAllocator& allocator, /* [out] */ SPtr& result)
        {
            auto output = _new(WRITESETSTORECOMPONENT_TAG, allocator) WriteSetStoreComponent();
            if (!output) { return STATUS_INSUFFICIENT_RESOURCES; }
            SPtr owner = output;
            try
            {
                output->items_ = Map(32, hash, Equal{&comparer});
            }
            catch (std::bad_alloc const&) { return STATUS_INSUFFICIENT_RESOURCES; }
            result = std::move(owner);
            return STATUS_SUCCESS;
        }

        bool ContainsKey(/* [in] */ TKey const& key) const { return items_.contains(key); }
        auto begin() const { return items_.begin(); }
        auto end() const { return items_.end(); }

        typename Item::SPtr Read(/* [in] */ TKey const& key) const
        {
            auto it = items_.find(key);
            return it == items_.end() ? nullptr : it->second;
        }

        void Add(/* [in] */ bool isIdempotent, /* [in] */ TKey const& key, /* [in] */ Item& item)
        {
            KInvariant(item.GetVersionSequenceNumber() >= 0);
            try
            {
                auto [it, inserted] = items_.try_emplace(key, &item);
                if (!inserted && (!isIdempotent || item.GetVersionSequenceNumber() > it->second->GetVersionSequenceNumber()))
                {
                    it->second = &item;
                }
            }
            catch (std::bad_alloc const&) { throw ktl::Exception(STATUS_INSUFFICIENT_RESOURCES); }
        }

        KSharedPtr<IEnumerator<TKey>> GetSortedKeyEnumerable(
            bool useFirstKey, TKey const& firstKey, bool useLastKey, TKey const& lastKey)
        {
            if (items_.empty()) { return nullptr; }
            auto comparer = items_.key_eq().comparer;
            std::vector<TKey> keys;
            try
            {
                keys.reserve(items_.size());
                for (auto const& [key, item] : items_)
                {
                    if (useFirstKey && comparer->Compare(key, firstKey) < 0) { continue; }
                    if (useLastKey && comparer->Compare(key, lastKey) > 0) { continue; }
                    keys.push_back(key);
                }
                std::sort(keys.begin(), keys.end(), [&](auto const& a, auto const& b) {
                    return comparer->Compare(a, b) < 0;
                });
            }
            catch (std::bad_alloc const&) { throw ktl::Exception(STATUS_INSUFFICIENT_RESOURCES); }

            auto snapshot = _new(WRITESETSTORECOMPONENT_TAG, this->GetThisAllocator()) KeySnapshot(std::move(keys));
            if (!snapshot) { throw ktl::Exception(STATUS_INSUFFICIENT_RESOURCES); }
            return snapshot;
        }

    private:
        struct Equal
        {
            KSharedPtr<IComparer<TKey>> comparer;
            bool operator()(TKey const& a, TKey const& b) const { return comparer->Compare(a, b) == 0; }
        };
        using Map = std::unordered_map<TKey, typename Item::SPtr, HashFunctionType, Equal>;
        Map items_;

        class KeySnapshot final : public IEnumerator<TKey>
        {
        public:
            explicit KeySnapshot(std::vector<TKey> keys) : keys_(std::move(keys)) {}
            bool MoveNext() override
            {
                if (next_ == keys_.size()) { return false; }
                ++next_;
                return true;
            }
            TKey Current() override
            {
                KInvariant(next_ > 0 && next_ <= keys_.size());
                return keys_[next_ - 1];
            }
        private:
            std::vector<TKey> keys_;
            size_t next_ = 0;
        };
    };

    template <typename TKey, typename TValue>
    WriteSetStoreComponent<TKey, TValue>::WriteSetStoreComponent() = default;

    template <typename TKey, typename TValue>
    WriteSetStoreComponent<TKey, TValue>::~WriteSetStoreComponent() = default;
}
