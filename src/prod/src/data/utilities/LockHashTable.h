// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <shared_mutex>

#include <atomic>
#include <unordered_map>

namespace Data
{
   namespace Utilities
   {
      class LockHashTable : public KObject<LockHashTable>, public KShared<LockHashTable>
      {
         K_FORCE_SHARED(LockHashTable)

      public:
         static ktl::StatusCode
            Create(
               /* [in] */ KAllocator& allocator,
               /* [out] */ LockHashTable::SPtr& result);

         LockHashValue::SPtr Find(std::uint64_t key) const
         {
            auto found = entries_.find(key);
            return found == entries_.end() ? nullptr : found->second;
         }

         __declspec(property(get = get_EmptyLocksCount)) std::int64_t EmptyLocksCount;
         std::int64_t get_EmptyLocksCount()
         {
             return emptyLocksCount_.load();
         }

         void EnterWriteLock();
         void ExitWriteLock();
         void EnterReadLock();
         void ExitReadLock();
         void Close();

         void IncrementEmptyLocksCount();
         void DecrementEmptyLocksCount();

      private:
         friend class LockManager;
         std::unordered_map<std::uint64_t, LockHashValue::SPtr> entries_;
         std::shared_mutex lockHashTableLock_;

         std::atomic<std::int64_t> emptyLocksCount_{0};
      };
   }
}


