// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <mutex>
#include <shared_mutex>
#include <unordered_map>

#define DICTIONARY_TAG 'stDC'

namespace Data
{
   namespace TStore
   {
      // TODO: Temporary name, Reconcile with ConcurrentDictionary post Ignite
      template<typename TKey, typename TValue>
      class ConcurrentDictionary2 sealed : public IDictionary<TKey, TValue>
      {
         K_FORCE_SHARED(ConcurrentDictionary2)

      public:
         typedef KDelegate<std::uint32_t(const TKey & Key)> HashFunctionType;

         static ktl::StatusCode Create(
            /* [in] */ std::uint32_t size,
            /* [in] */ HashFunctionType func,
            /* [in] */ IComparer<TKey> & keyComparer,
            /* [in] */ KAllocator & allocator,
            /* [out] */ SPtr & result)
         {
            SPtr output = _new(DICTIONARY_TAG, allocator) ConcurrentDictionary2();
            if (!output) { return STATUS_INSUFFICIENT_RESOURCES; }
            try { output->items_ = Map(size, func, Equal{&keyComparer}); }
            catch (std::bad_alloc const&) { return STATUS_INSUFFICIENT_RESOURCES; }

            result = std::move(output);
            return STATUS_SUCCESS;
         }

         bool ContainsKey(/* [in] */ TKey const & key) const override
         {
             std::shared_lock guard(lock_);
             return items_.contains(key);
         }

		 __declspec(property(get = get_Count)) std::uint32_t Count;
         std::uint32_t get_Count() const override
         {
             std::shared_lock guard(lock_);
             return static_cast<std::uint32_t>(items_.size());
         }

         void Add(/* [in] */ TKey const & key, /* [in] */ TValue const & value) override
         {
             if (!TryAdd(key, value)) { throw ktl::Exception(STATUS_OBJECT_NAME_COLLISION); }
         }

         bool TryAdd(/* [in] */ TKey const & key, /* [in] */ TValue const & value)
         {
             std::unique_lock guard(lock_);
             try { return items_.try_emplace(key, value).second; }
             catch (std::bad_alloc const&) { throw ktl::Exception(STATUS_INSUFFICIENT_RESOURCES); }
         }

         void AddOrUpdate(/* [in] */ TKey& key, /* [in] */ TValue& value)
         {
             std::unique_lock guard(lock_);
             try { items_.insert_or_assign(key, value); }
             catch (std::bad_alloc const&) { throw ktl::Exception(STATUS_INSUFFICIENT_RESOURCES); }
         }

         bool TryGetValue(/* [in] */ TKey const & key, /* [out] */ TValue& value) const override
         {
             std::shared_lock guard(lock_);
             auto found = items_.find(key);
             if (found == items_.end()) { return false; }
             value = found->second;
             return true;
         }

         bool Remove(/* [in] */ TKey const & key) override
         {
             std::unique_lock guard(lock_);
             return items_.erase(key) != 0;
         }

         KSharedPtr<IEnumerator<KeyValuePair<TKey, TValue>>> GetEnumerator() const override
         {
             throw ktl::Exception(STATUS_NOT_IMPLEMENTED);
         }

         void Clear() override
         {
             throw ktl::Exception(STATUS_NOT_IMPLEMENTED);
         }

      private:
         struct Equal
         {
             KSharedPtr<IComparer<TKey>> comparer;
             bool operator()(TKey const& a, TKey const& b) const { return comparer->Compare(a, b) == 0; }
         };
         using Map = std::unordered_map<TKey, TValue, HashFunctionType, Equal>;
         Map items_;
         mutable std::shared_mutex lock_;
      };

      template<typename TKey, typename TValue>
      ConcurrentDictionary2<TKey, TValue>::ConcurrentDictionary2() = default;

      template<typename TKey, typename TValue>
      ConcurrentDictionary2<TKey, TValue>::~ConcurrentDictionary2()
      {
      }
   }
}

