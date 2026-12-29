// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
   namespace Utilities
   {
      class LockManager;
      class LockControlBlock : public KObject<LockControlBlock>, public KShared<LockControlBlock> //public ILock
      {
         K_FORCE_SHARED(LockControlBlock)
      public:
         static ktl::StatusCode
            Create(
               LockManager& lockManager,
               std::int64_t owner,
               std::uint64_t resourceNameHash,
               LockMode::Enum mode,
               Common::TimeSpan timeout,
               LockStatus::Enum status,
               bool isUpgraded,
               KAllocator& Allocator,
               LockControlBlock::SPtr& Result);

         __declspec(property(get = get_LockCount, put = set_LockCount)) std::uint32_t LockCount;
         std::uint32_t get_LockCount() const
         {
            return count_;
         }

         void set_LockCount(std::uint32_t value)
         {
            count_ = value;
         }

         __declspec(property(get = get_Waiter, put = set_Waiter)) KSharedPtr<ktl::AwaitableCompletionSource<KSharedPtr<LockControlBlock>>> Waiter;
         KSharedPtr<ktl::AwaitableCompletionSource<KSharedPtr<LockControlBlock>>> get_Waiter() const
         {
            return waiterSPtr_;
         }

         void set_Waiter(ktl::AwaitableCompletionSource<KSharedPtr<LockControlBlock>>& value)
         {
            waiterSPtr_ = &value;
         }

         __declspec(property(get = get_LockResourceNameHash, put = set_LockResourceNameHash)) std::uint64_t LockResourceNameHash;
         std::uint64_t get_LockResourceNameHash() const
         {
            return lockResourceNameHash_;
         }

         void set_LockResourceNameHash(std::uint64_t value)
         {
            lockResourceNameHash_ = value;
         }

         std::int64_t GetOwner() const /*override*/;
         LockMode::Enum GetLockMode() const /*override*/;
         Common::TimeSpan GetTimeOut() const /*override*/;
         LockStatus::Enum GetStatus() const /*override*/;
         std::int64_t GetGrantedTime() const /*override*/;
         std::uint32_t GetCount() const /*override*/;
         bool IsUgraded() const /*override*/;
         KSharedPtr<LockManager> GetLockManager() const /*override*/;

         void SetGrantedTime(std::int64_t value);
         void SetStatus(LockStatus::Enum lockStatus);

         void StartExpire();
         bool StopExpire();
         void Close();

      private:
         LockControlBlock(
            LockManager& lockManager,
            std::int64_t owner,
            std::uint64_t resourceNameHash,
            LockMode::Enum mode,
            Common::TimeSpan timeout,
            LockStatus::Enum status,
            bool isUpgraded);

         void Expire(
            KAsyncContextBase* const,
            KAsyncContextBase&);

         KSharedPtr<LockManager> lockManagerSPtr_;
         std::int64_t lockOwner_;
         std::uint64_t lockResourceNameHash_;
         LockMode::Enum lockMode_;
         Common::TimeSpan timeOut_;
         LockStatus::Enum lockStatus_;
         std::uint32_t lockCount_;
         std::uint64_t grantTime_;
         KSharedPtr<ktl::AwaitableCompletionSource<KSharedPtr<LockControlBlock>>> waiterSPtr_;
         bool isUpgradedLock_;
         std::uint32_t count_;
         KTimer::SPtr timerSPtr_;
      };
   }
}
