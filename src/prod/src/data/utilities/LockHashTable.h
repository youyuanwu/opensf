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
         static NTSTATUS
            Create(
               __in KAllocator& allocator,
               __out LockHashTable::SPtr& result);

         LockHashValue::SPtr Find(ULONG64 key) const
         {
            auto found = entries_.find(key);
            return found == entries_.end() ? nullptr : found->second;
         }

         __declspec(property(get = get_EmptyLocksCount)) LONG64 EmptyLocksCount;
         LONG64 get_EmptyLocksCount()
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
         std::unordered_map<ULONG64, LockHashValue::SPtr> entries_;
         std::shared_mutex lockHashTableLock_;

         std::atomic<LONG64> emptyLocksCount_{0};
      };
   }
}


