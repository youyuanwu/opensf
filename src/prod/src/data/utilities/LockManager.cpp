// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "AllocationTags.h"
#include "LockTypes.h"
#include "StatusConverter.h"

import std;
import opensf.common.formatting;

using namespace ktl;
using namespace Data::Utilities;

#define LockManagerApiEntry() \
    if (!TryAcquireServiceActivity()) { throw ktl::Exception(StatusConverter::ObjectClosed); } \
    KFinally([&] { ReleaseServiceActivity(); })

#define LOCKMANAGER_TAG 'rgML'

LockManager::LockManager() = default;

LockManager::~LockManager()
{
}

ktl::StatusCode
LockManager::Create(
    /* [in] */ KAllocator& allocator,
    /* [out] */ LockManager::SPtr& result)
{
    ktl::StatusCode status;
    LockManager::SPtr output = _new(LOCKMANAGER_TAG, allocator) LockManager();

    if (!output)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    status = output->Status();
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    result = std::move(output);
    return STATUS_SUCCESS;
}

ktl::Awaitable<void> LockManager::OpenAsync() noexcept
{
    ktl::kservice::OpenAwaiter::SPtr openAwaiter;
    ktl::StatusCode status = ktl::kservice::OpenAwaiter::Create(GetThisAllocator(), GetThisAllocationTag(), *this, openAwaiter);
    THROW_ON_FAILURE(status);
    status = co_await *openAwaiter;
    ASSERT_IFNOT(ktl::status::succeeded(status), "Unsucessful open. Status: {1}", status);
}

ktl::Awaitable<void> LockManager::CloseAsync() noexcept
{
    //
    // Set the status to closed. New lock request will be timed-out immediately.
    //
    status_ = false;
    // Close the table lock to force all outstanding prime lock requests to finish (i.e. prime lock acquires with infinite timeouts)
    tableLockSPtr_->Close();
    ktl::kservice::CloseAwaiter::SPtr closeAwaiter;
    ktl::StatusCode status = ktl::kservice::CloseAwaiter::Create(GetThisAllocator(), GetThisAllocationTag(), *this, closeAwaiter);
    THROW_ON_FAILURE(status);
    status = co_await *closeAwaiter;
    ASSERT_IFNOT(ktl::status::succeeded(status), "Unsuccessful close. Status: {0}", status);
}

 ktl::Awaitable<void> LockManager::AcquirePrimeLockAsync(
     /* [in] */ LockMode::Enum lockMode,
     /* [in] */ Common::TimeSpan timeout/*, CancellationToekn*/)
{
    LockManagerApiEntry();
    ASSERT_IFNOT(timeout >= Common::TimeSpan::Zero, "Invalid timeout={0}", timeout.TotalMilliseconds());

    if (lockMode == LockMode::Shared)
    {
        bool lockAcquired = co_await tableLockSPtr_->AcquireReadLockAsync(static_cast<std::uint32_t>(timeout.TotalMilliseconds()));
        if (lockAcquired == false)
        {
            throw ktl::Exception(StatusConverter::Timeout);
        }
    }
    else if(lockMode == LockMode::Enum::Exclusive)
    {
        bool lockAcquired = co_await tableLockSPtr_->AcquireWriteLockAsync(static_cast<std::uint32_t>(timeout.TotalMilliseconds()));
        if (lockAcquired == false)
        {
            throw ktl::Exception(StatusConverter::Timeout);
        }
    }
    else
    {
        CODING_ERROR_ASSERT(false);
    }
}

 void LockManager::ReleasePrimeLock(/* [in] */ LockMode::Enum lockMode)
 {
    LockManagerApiEntry();

    ASSERT_IFNOT(lockMode == LockMode::Enum::Shared || lockMode == LockMode::Enum::Exclusive, "Invalid lock mode={0}", static_cast<int>(lockMode));
    if (lockMode == LockMode::Enum::Shared)
    {
       tableLockSPtr_->ReleaseReadLock();
    }
    else
    {
       tableLockSPtr_->ReleaseWriteLock();
    }
 }

 ktl::Awaitable<KSharedPtr<LockControlBlock>> LockManager::AcquireLockAsync(
    /* [in] */ std::int64_t owner,
    /* [in] */ std::uint64_t resourceNameHash,
    /* [in] */ LockMode::Enum mode,
    /* [in] */ Common::TimeSpan timeout)
 {
    LockManagerApiEntry();

    //
    // Check arguments.
    //
     ASSERT_IFNOT(timeout >= Common::TimeSpan::Zero, "Invalid timeout {0}", timeout.TotalMilliseconds());

    if (mode == LockMode::Enum::Free)
    {
        throw ktl::Exception(STATUS_INVALID_PARAMETER_3);
    }

    AwaitableCompletionSource<KSharedPtr<LockControlBlock>>::SPtr waiterTcs = nullptr;
    ktl::StatusCode status = AwaitableCompletionSource<KSharedPtr<LockControlBlock>>::Create(GetThisAllocator(), 0, waiterTcs);
    THROW_ON_FAILURE(status);
    LockHashValue::SPtr lockHashValueSPtr = nullptr;
    std::uint32_t lockHashTableIndex = static_cast<std::uint32_t>(resourceNameHash % lockHashTableCount_);
    auto lockHashTableSPtr = lockHashTables_[lockHashTableIndex];
    auto isGranted = false;
    auto isPending = false;
    auto duplicate = false;
    auto isUpgrade = false;

    // Acquire first level lock
    lockHashTableSPtr->EnterReadLock();

    if (!status_)
    {
       //
       // Release first level lock.
       //
       lockHashTableSPtr->ExitReadLock();

       //
       // Timeout lock request immediately.
       //
       LockControlBlock::SPtr lockControlBlockSPtr = nullptr;
       status = LockControlBlock::Create(*this, owner, resourceNameHash, mode, timeout, LockStatus::Invalid, false, GetThisAllocator(), lockControlBlockSPtr);
       THROW_ON_FAILURE(status);
       waiterTcs->SetResult(lockControlBlockSPtr);
       return waiterTcs->GetAwaitable();
    }

    LockMode::Enum tableLockMode = LockMode::Enum::Shared;
    lockHashValueSPtr = lockHashTableSPtr->Find(resourceNameHash);
    if (!lockHashValueSPtr)
    {
        // Didn't find the lock hash, so try again in exclusive mode in case we need to insert
       lockHashTableSPtr->ExitReadLock();
       lockHashTableSPtr->EnterWriteLock();

       lockHashValueSPtr = lockHashTableSPtr->Find(resourceNameHash);
       tableLockMode = LockMode::Enum::Exclusive;
    }

    //
    // Find the lock resource entry, if it exists.
    //
    if (lockHashValueSPtr)
    {
       //
       // Acquire second level lock.
       //
       lockHashValueSPtr->EnterWriteLock();

       //
       // Release first level lock.
       //
       switch (tableLockMode)
       {
       case LockMode::Shared:
           lockHashTableSPtr->ExitReadLock();
           break;
       case LockMode::Exclusive:
           lockHashTableSPtr->ExitWriteLock();
           break;
       default:
           ASSERT_IFNOT(false, "Unhandled lock mode={0}", static_cast<int>(tableLockMode));
       }

       //
       // Attempt to find the lock owner in the granted list.
       //
       auto& resource = lockHashValueSPtr->ResourceControlBlock;
       auto lockControlBlockSPtr = resource.FindGranted(owner);
       if (lockControlBlockSPtr == nullptr)
       {
          //
          // Lock owner not found in the granted list. 
          //
          if (!resource.WaitingQueue.empty())
          {
             //
             // There are already waiters for this lock. The request therefore cannot be granted in fairness.
             //
             isPending = true;
          }
          else
          {
             if (IsCompatible(mode, resource.LockModeGranted))
             {
                isGranted = true;
             }
             else
             {
                isPending = true;
             }
          }
       }
       else
       {
          //
          // Lock owner found in the granted list.
          //
          if (lockControlBlockSPtr->GetLockMode() == mode)
          {
             //
             // This is a duplicate request from the same lock owner with the same lock mode.
             // Grant it immediately, since it is already granted.
             //
             isGranted = true;
             duplicate = true;
          }
          else
          {
             //
             // The lock owner is requesting a new lock mode (upgrade or downgrade).
             // There are two cases for which the request will be granted.
             // 1. The lock mode requested is compatible with the existent granted mode.
             // 2. There is a single lock owner in the granted list.
             //
             if (IsCompatible(mode, resource.LockModeGranted) || resource.IsSingleLockOwnerGranted(owner))
             {
                //
                // Fairness might be violated in this case, in case existent waiters exist.
                // The reason for violating fairness is that the lock is already granted to this lock owner.
                //
                isGranted = true;
             }
             else
             {
                isPending = true;
                isUpgrade = true;
             }
          }
       }

       //
       // Internal state checks.
       //
       ASSERT_IFNOT(isGranted || isPending, "Invalid state. isGranted={0} isPending={1}", isGranted, isPending);
       if (isGranted)
       {
          //
          // Check to see if the lock request is a duplicate request.
          //
          if (!duplicate)
          {
             //
             // The lock request is added to the granted list and the granted mode is re-computed.
             //
             status = LockControlBlock::Create(*this, owner, resourceNameHash, mode, timeout, LockStatus::Granted, false, GetThisAllocator(), lockControlBlockSPtr);
             THROW_ON_FAILURE(status);
             lockControlBlockSPtr->SetGrantedTime(KDateTime::Now());

             //
             // Grant the max lock mode.
             //
             bool wasEmpty = !resource.HasClients();
             status = resource.AddGranted(lockControlBlockSPtr);

             if (wasEmpty)
             {
                 lockHashTableSPtr->DecrementEmptyLocksCount();
             }

             ASSERT_IFNOT(ktl::status::succeeded(status), "Failed to append to granted list. status={0}", status);

             //
             // Set the lock resource granted lock status.
             //
             resource.LockModeGranted = ConvertToMaxLockMode(mode, resource.LockModeGranted);
          }
          else
          {
             //
             // Return existent lock control block.
             //
             ASSERT_IFNOT(lockControlBlockSPtr != nullptr, "existing lock control block is null");
             lockControlBlockSPtr->LockCount++;
          }

          //
          // Release second level lock.
          //
          lockHashValueSPtr->ExitWriteLock();

          //
          // Return immediately.
          //
          waiterTcs->SetResult(lockControlBlockSPtr);
          return waiterTcs->GetAwaitable();
       }
       else
       {
          //
          // Check to see if this is an instant lock.
          //
          if (timeout == Common::TimeSpan::Zero)
          {
             //
             // Release second level lock.
             //
             lockHashValueSPtr->ExitWriteLock();

             //
             // Timeout lock request immediately.
             //
             status = LockControlBlock::Create(*this, owner, resourceNameHash, mode, timeout, LockStatus::Timeout, false, GetThisAllocator(), lockControlBlockSPtr);
             THROW_ON_FAILURE(status);
             waiterTcs->SetResult(lockControlBlockSPtr);
             return waiterTcs->GetAwaitable();
          }

          //
          // The lock request is added to the waiting list.
          //
          status = LockControlBlock::Create(*this, owner, resourceNameHash, mode, timeout, LockStatus::Pending, isUpgrade, GetThisAllocator(), lockControlBlockSPtr);
          THROW_ON_FAILURE(status);
          status = resource.Enqueue(lockControlBlockSPtr);
          ASSERT_IFNOT(ktl::status::succeeded(status), "Failed to enqueue lock request. status={0}", status);

          //
          // Set the waiting completion task source on the lock control block.
          //
          AwaitableCompletionSource<KSharedPtr<LockControlBlock>>::SPtr lWaiterTcs = nullptr;
          status = AwaitableCompletionSource<KSharedPtr<LockControlBlock>>::Create(GetThisAllocator(), 0, lWaiterTcs);
          THROW_ON_FAILURE(status);
          lockControlBlockSPtr->Waiter = *lWaiterTcs;

          //
          // Start the expiration for this lock control block.
          //
          lockControlBlockSPtr->StartExpire();

          //
          // Release second level lock.
          //
          lockHashValueSPtr->ExitWriteLock();

          //
          // Done with this request. The task is pending.
          //
          return lWaiterTcs->GetAwaitable();
       }
    }
    else
    {
       LockControlBlock::SPtr lockControlBlockSPtr = nullptr;
       {
           KInvariant(tableLockMode == LockMode::Exclusive);
           KFinally([&] { lockHashTableSPtr->ExitWriteLock(); });
           status = LockHashValue::Create(GetThisAllocator(), lockHashValueSPtr);
           THROW_ON_FAILURE(status);
           status = LockControlBlock::Create(*this, owner, resourceNameHash, mode, timeout, LockStatus::Granted, false, GetThisAllocator(), lockControlBlockSPtr);
           THROW_ON_FAILURE(status);
           lockControlBlockSPtr->SetGrantedTime(KDateTime::Now());
           status = lockHashValueSPtr->ResourceControlBlock.AddGranted(lockControlBlockSPtr);
           THROW_ON_FAILURE(status);
           lockHashValueSPtr->ResourceControlBlock.LockModeGranted = ConvertToMaxLockMode(mode, LockMode::Free);
           try { KInvariant(lockHashTableSPtr->entries_.emplace(resourceNameHash, lockHashValueSPtr).second); }
           catch (std::bad_alloc const&) { throw ktl::Exception(STATUS_INSUFFICIENT_RESOURCES); }
       }

       //
       // Return immediately.
       //
       waiterTcs->SetResult(lockControlBlockSPtr);
       return waiterTcs->GetAwaitable();
    }
 }

 UnlockStatus::Enum LockManager::ReleaseLock(/* [in] */ LockControlBlock& acquiredLock)
 {
    LockManagerApiEntry();
    LockHashValue::SPtr lockHashValueSPtr = nullptr;
    std::uint32_t lockHashTableIndex = static_cast<std::uint32_t>(acquiredLock.LockResourceNameHash % lockHashTableCount_);
    auto lockHashTableSPtr = lockHashTables_[lockHashTableIndex];

    //
    // Acquire first level lock.
    //
    lockHashTableSPtr->EnterReadLock();

    //
    // Find the right lock resource, if it exists.
    //
    lockHashValueSPtr = lockHashTableSPtr->Find(acquiredLock.LockResourceNameHash);
    if (lockHashValueSPtr)
    {
        if (lockHashTableSPtr->EmptyLocksCount > clearLocksThreshold_ &&
            !lockReleasedCleanupInProgress_[lockHashTableIndex].exchange(true))
        {
            ktl::Task task = ClearLocksInBackground(lockHashTableIndex);
            ASSERT_IFNOT(task.IsTaskStarted(), "Failed to start clear locks background task");
        }

       //
       // Acquire second level lock.
       //
       lockHashValueSPtr->EnterWriteLock();

       //
       // Release first level lock.
       //
       lockHashTableSPtr->ExitReadLock();

       auto& granted = lockHashValueSPtr->ResourceControlBlock.GrantedList;
       auto found = std::find_if(granted.begin(), granted.end(),
          [&](auto const& request) { return request.RawPtr() == &acquiredLock; });
       if (found == granted.end())
       {
          //
          // Release second level lock.
          //
          lockHashValueSPtr->ExitWriteLock();

          //
          // If no lock owner found, return immediately.
          //
          return UnlockStatus::Enum::NotGranted;
       }

       //
       // Decrement the lock count for this granted lock.
       //
       acquiredLock.LockCount--;

       //
       // Check if the lock can be removed.
       //
       if (acquiredLock.LockCount == 0)
       {
          //
          // Remove the lock control block for this lock owner.
          //
          granted.erase(found);

          if (!lockHashValueSPtr->ResourceControlBlock.HasClients())
          {
              lockHashTableSPtr->IncrementEmptyLocksCount();
          }

          //
          // This lock control block cannot be reused after this call.
          //
          if (acquiredLock.StopExpire())
          {
             acquiredLock.Close();
          }

          //
          // Recompute the new grantees and lock granted mode.
          RecomputeLockGrantees(*lockHashValueSPtr, acquiredLock, false);
       }

       //
       // Release second level lock.
       //
       lockHashValueSPtr->ExitWriteLock();

       return UnlockStatus::Enum::Success;
    }
    else
    {
       //
       // Release first level lock.
       //
       lockHashTableSPtr->ExitReadLock();

       //
       // Return immediately.
       //
       return UnlockStatus::Enum::UnknownResource;
    }
 }

 void LockManager::RecomputeLockGrantees(
    /* [in] */ LockHashValue & lockHashValue,
    /* [in] */ LockControlBlock & releasedLockControlBlock,
    /* [in] */ bool isExpired)
 {
    auto& resource = lockHashValue.ResourceControlBlock;
    auto& waiting = resource.WaitingQueue;
    auto resourceNameHash = releasedLockControlBlock.LockResourceNameHash;
    std::uint32_t lockHashTableIndex = static_cast<std::uint32_t>(resourceNameHash % lockHashTableCount_);

    //
    // Check if there is only one lock owner in the granted list.
    //
    // tood: pass min value.
    auto isSingleLockOwner = resource.IsSingleLockOwnerGranted(INT32_MIN);
    LockMode::Enum currentGrantedMode = resource.LockModeGranted;

    //
    // Validate that the granted list is consistent
    //
    if (!isExpired && !resource.GrantedList.empty())
    {
#ifdef DBG
        for (auto const& grantedLockControlBlock : resource.GrantedList)
        {
            ASSERT_IFNOT(grantedLockControlBlock->GetStatus() == LockStatus::Enum::Granted, "Lock in granted list should have granted status");
        }

        if (!isSingleLockOwner)
        {
            ValidateLockResourceControlBlock(resource, releasedLockControlBlock);
        }
#endif
        if (currentGrantedMode == LockMode::Enum::Update && releasedLockControlBlock.GetLockMode() == LockMode::Enum::Update)
        {
            // If releasing an updater and granted list is not empty, then new mode is shared unless there is another same owner updater
            resource.LockModeGranted = LockMode::Enum::Shared;
            for (auto const& grantedLockControlBlock : resource.GrantedList)
            {
                if (grantedLockControlBlock->GetLockMode() == LockMode::Enum::Update)
                {
                    ASSERT_IFNOT(grantedLockControlBlock->GetOwner() == releasedLockControlBlock.GetOwner(), "All update locks should belong to the same owner");
                    resource.LockModeGranted = LockMode::Enum::Update;
                    break;
                }
            }
        }

        if (isSingleLockOwner)
        {
            // Upgrade the lock to the grantee with the highest lock mode
            auto modeToGrant = LockMode::Enum::Free;
            for (auto const& grantedLockControlBlock : resource.GrantedList)
            {
                modeToGrant = ConvertToMaxLockMode(grantedLockControlBlock->GetLockMode(), modeToGrant);
                if (modeToGrant == LockMode::Enum::Exclusive)
                {
                    // Can't go higher than exclusive, so break out early
                    break;
                }
            }

            resource.LockModeGranted = modeToGrant;
        }
    }
    
    if (resource.GrantedList.empty())
    {
        resource.LockModeGranted = LockMode::Enum::Free;
    }

    //
    // Go over remaining waiting queue and determine if any new waiter can be granted the lock.
    //
    auto const firstNewGrant = resource.GrantedList.size();
    for (auto const& lockControlBlockSPtr : waiting)
    {
       //
       // Internal state checks.
       //
       ASSERT_IFNOT(lockControlBlockSPtr->GetStatus() == LockStatus::Enum::Pending, "Lock in waiting queue should have pending status");

       //
       // Check lock compatibility.
       //
       if (IsCompatible(lockControlBlockSPtr->GetLockMode(), resource.LockModeGranted) ||
          resource.IsSingleLockOwnerGranted(lockControlBlockSPtr->GetOwner()))
       {
          //
          // Set lock status to success.
          //
          lockControlBlockSPtr->SetStatus(LockStatus::Enum::Granted);
          lockControlBlockSPtr->SetGrantedTime(KDateTime::Now());

          //
          // Upgrade the lock mode.
          //
          resource.LockModeGranted = ConvertToMaxLockMode(lockControlBlockSPtr->GetLockMode(), resource.LockModeGranted);

          //
          // This waiter has successfully waited for the lock.
          //
          ktl::StatusCode status = resource.AddGranted(lockControlBlockSPtr);
          KInvariant(ktl::status::succeeded(status));

          // Since there was a waiter that has moved to granted, the total number of lock clients remains unchanged

          //
          // Stop the expiration timer for this waiter.
          //
          lockControlBlockSPtr->StopExpire();
       }
       else
       {
          //
          // Cannot unblock the rest of the waiters since at least one was found 
          // that has an incompatible lock mode.
          //
          break;
       }
    }

    //
    // The newly granted suffix owns the waiting prefix in the same order.
    //
    auto const grantedWaiters = resource.GrantedList.size() - firstNewGrant;
    waiting.erase(waiting.begin(), waiting.begin() + grantedWaiters);
    for (auto index = firstNewGrant; index < resource.GrantedList.size(); ++index)
    {
       auto completedWaiter = resource.GrantedList[index];
       bool result = completedWaiter->Waiter->TrySetResult(completedWaiter);
       KInvariant(result);
    }

    //
    // If there are no granted or waiting lock owner, we can clean up this lock resource lazily.
    //
    if (!resource.HasClients())
    {
       if (!status_)
       {
          auto task = ClearLocksInBackground(lockHashTableIndex);
          ASSERT_IFNOT(task.IsTaskStarted(), "Failed to start clear locks background task");
       }
    }
 }

 void LockManager::ValidateLockResourceControlBlock(
     /* [in] */ LockResourceControlBlock & lockResourceControlBlock,
     /* [in] */ LockControlBlock & releasedLock)
 {
     auto currentGrantedMode = lockResourceControlBlock.LockModeGranted;
     auto releaseMode = releasedLock.GetLockMode();

     if (releaseMode == LockMode::Enum::Shared && currentGrantedMode == LockMode::Enum::Shared)
     {
         // Granted list must be all readers
         for (auto const& grantee : lockResourceControlBlock.GrantedList)
         {
             ASSERT_IFNOT(grantee->GetLockMode() == LockMode::Enum::Shared, "Expected a shared lock");
         }
     }
     else if (releaseMode == LockMode::Enum::Shared && currentGrantedMode == LockMode::Enum::Exclusive)
     {
         ASSERT_IFNOT(false, "There must not be any shared locks if an exclusive has been granted");
     }
     else if (releaseMode == LockMode::Enum::Shared && currentGrantedMode == LockMode::Enum::Update)
     {
         // Granted list should be many readers and same owner updaters
         std::int64_t updatesOwner = -1;
         for (auto const& grantee : lockResourceControlBlock.GrantedList)
         {
             if (grantee->GetLockMode() == LockMode::Enum::Update)
             {
                 if (updatesOwner == -1)
                 {
                     updatesOwner = grantee->GetOwner();
                 }

                 ASSERT_IFNOT(grantee->GetOwner() == updatesOwner, "All updates should be owned by the same owner");
             }

             ASSERT_IFNOT(grantee->GetLockMode() == LockMode::Enum::Shared || grantee->GetLockMode() == LockMode::Enum::Update, "Lock resource with Update granted mode has invalid granted list");
         }
     }

     else if (releaseMode == LockMode::Enum::Exclusive && currentGrantedMode == LockMode::Enum::Shared)
     {
         ASSERT_IFNOT(false, "When releasing an Exclusive lock there should not be a Shared lock");
     }
     else if (releaseMode == LockMode::Enum::Exclusive && currentGrantedMode == LockMode::Enum::Exclusive)
     {
         ASSERT_IFNOT(false, "When releasing an Exclusive lock there should not be antoher Exclusive lock");
     }
     else if (releaseMode == LockMode::Enum::Exclusive && currentGrantedMode == LockMode::Enum::Update)
     {
         ASSERT_IFNOT(false, "When releasing an Exclusive lock there should not be antoher Exclusive lock");
     }

     else if (releaseMode == LockMode::Enum::Update && currentGrantedMode == LockMode::Enum::Shared)
     {
         ASSERT_IFNOT(false, "When releasing an Update lock the current granted mode should not be Shared");
     }
     else if (releaseMode == LockMode::Enum::Update && currentGrantedMode == LockMode::Enum::Exclusive)
     {
         ASSERT_IFNOT(false, "When releasing an Update lock the current granted mode should not be Exclusive");
     }
     else if (releaseMode == LockMode::Enum::Update && currentGrantedMode == LockMode::Enum::Update)
     {
         // Must be readers and updaters, all updaters from the same owner
         std::int64_t updatesOwner = -1;
         for (auto const& grantee : lockResourceControlBlock.GrantedList)
         {
             if (grantee->GetLockMode() == LockMode::Enum::Update)
             {
                 if (updatesOwner == -1)
                 {
                     updatesOwner = grantee->GetOwner();
                 }

                 ASSERT_IFNOT(grantee->GetOwner() == updatesOwner, "All updates should be owned by the same owner");
             }

             ASSERT_IFNOT(grantee->GetLockMode() == LockMode::Enum::Shared || grantee->GetLockMode() == LockMode::Enum::Update, "Lock resource with Update granted mode has invalid granted list");
         }
     }
 }

 bool LockManager::ExpireLock(/* [in] */ LockControlBlock& lockControlBlock)
 {
    LockManagerApiEntry();

    LockControlBlock::SPtr lockControlBlockSPtr = &lockControlBlock;
    LockHashValue::SPtr lockHashValueSPtr = nullptr;
    std::uint32_t lockHashTableIndex = static_cast<std::uint32_t>(lockControlBlockSPtr->LockResourceNameHash % lockHashTableCount_);
    auto lockHashTableSPtr = lockHashTables_[lockHashTableIndex];

    //
    // Acquire first level lock.
    //
    lockHashTableSPtr->EnterWriteLock();

    //
    // Find the right lock resource.
    //
    lockHashValueSPtr = lockHashTableSPtr->Find(lockControlBlockSPtr->LockResourceNameHash);
    if (lockHashValueSPtr)
    {
       //
       // Acquire second level lock.
       //
       lockHashValueSPtr->EnterWriteLock();

       //
       // Release first level lock.
       //
       lockHashTableSPtr->ExitWriteLock();

       //
       // Find the lock control block for this lock owner in the waiting list.
       //
       auto& waiting = lockHashValueSPtr->ResourceControlBlock.WaitingQueue;
       auto found = std::find_if(waiting.begin(), waiting.end(),
          [&](auto const& request) { return request.RawPtr() == &lockControlBlock; });
       if (found == waiting.end())
       {
          //
          // Release second level lock.
          //
          lockHashValueSPtr->ExitWriteLock();

          //
          // There must have been an unlock that granted it in the meantime or it has expired already before.
          //
          return false;
       }

       //
       // Internal state checks.
       //
       KInvariant(lockControlBlockSPtr->GetStatus() == LockStatus::Enum::Pending);

       //
       // Remove lock owner from waiting list.
       //
       bool wasHead = found == waiting.begin();
       waiting.erase(found);

       // Lock only expired because someone else was granted, so no need to update lock hash table's empty locks count

       //
       // Clear the lock timer.
       //
       lockControlBlockSPtr->StopExpire();

       //
       // Set the correct lock status.
       //
       lockControlBlockSPtr->SetStatus(LockStatus::Enum::Timeout);
       lockControlBlockSPtr->LockCount = 0;

       //
       // Recompute the new grantees and lock granted mode.
       //
       if (wasHead)
       {
          RecomputeLockGrantees(*lockHashValueSPtr, *lockControlBlockSPtr, true);
       }

       //
       // Release second level lock.
       //
       lockHashValueSPtr->ExitWriteLock();

       //
       // Complete the waiter.
       //
       lockControlBlockSPtr->Waiter->SetResult(lockControlBlockSPtr);
       //lockControlBlockSPtr->ClearWaiter();
       return true;
    }
    else
    {
       //
       // Release first level lock.
       //
       lockHashTableSPtr->ExitWriteLock();
    }

    return false;
 }

 ktl::Task LockManager::ClearLocksInBackground(/* [in] */ std::uint32_t lockHashTableIndex)
 {
     co_await CorHelper::ThreadPoolThread(this->GetThisKtlSystem().DefaultThreadPool());

     bool isOpen = status_ == true && TryAcquireServiceActivity();
     if (isOpen)
     {
         KFinally([&] { ReleaseServiceActivity(); });
         ClearLocks(lockHashTableIndex);
     }
 }

 void LockManager::ClearLocks(/* [in] */ std::uint32_t lockHashTableIndex)
 {
    auto lockHashTableSPtr = lockHashTables_[lockHashTableIndex];
    std::vector<LockHashValue::SPtr> cleared;

    //
    // Acquire first level lock.
    //
    lockHashTableSPtr->EnterWriteLock();

    auto& entries = lockHashTableSPtr->entries_;
    try { cleared.reserve(entries.size()); }
    catch (std::bad_alloc const&)
    {
        lockReleasedCleanupInProgress_[lockHashTableIndex] = false;
        lockHashTableSPtr->ExitWriteLock();
        return;
    }
    for (auto it = entries.begin(); it != entries.end();)
    {
       auto const& lockHashValueSPtr = it->second;

       //
       // Acquire second level lock.
       //
       lockHashValueSPtr->EnterWriteLock();

       //
       // If there are no granted or waiting lock owners, we can clean up this lock resource.
       //
       bool hasClients = lockHashValueSPtr->ResourceControlBlock.HasClients();
       if (hasClients && !status_)
       {
          for (auto const& item : lockHashValueSPtr->ResourceControlBlock.GrantedList)
          {
             KInvariant(item->GetStatus() == LockStatus::Enum::Granted);
          }
       }

       //
       // Release second level lock.
       //
       lockHashValueSPtr->ExitWriteLock();
       if (hasClients) { ++it; continue; }
       cleared.push_back(std::move(it->second));
       it = entries.erase(it);
       lockHashTableSPtr->DecrementEmptyLocksCount();
    }

    //
    // Indicate that the next clean up task can start if needed.
    //
    lockReleasedCleanupInProgress_[lockHashTableIndex] = false;

    //
    // Release first level lock.
    //
    lockHashTableSPtr->ExitWriteLock();

    //
    // Close outside the table lock.
    //
    for (auto const& item : cleared)
    {
       item->Close();
    }
 }


 bool LockManager::IsCompatible(
    /* [in] */ LockMode::Enum modeRequested,
    /* [in] */ LockMode::Enum modeGranted)
 {
    // Rows: granted; columns: requested (Free, Shared, Exclusive, Update).
    using namespace LockMode;
    static constexpr std::array table{
        std::array{true, true, true, true},
        std::array{true, true, false, true},
        std::array{true, false, false, false},
        std::array{true, false, false, false}
    };
    KInvariant(modeGranted < table.size() && modeRequested < table.size());
    return table[modeGranted][modeRequested];
 }

 LockMode::Enum LockManager::ConvertToMaxLockMode(
    /* [in] */ LockMode::Enum modeRequested,
    /* [in] */ LockMode::Enum modeGranted)
 {
    // Rows: granted; columns: requested (Free, Shared, Exclusive, Update).
    using namespace LockMode;
    static constexpr std::array table{
        std::array{Free, Shared, Exclusive, Update},
        std::array{Shared, Shared, Exclusive, Update},
        std::array{Exclusive, Exclusive, Exclusive, Exclusive},
        std::array{Update, Update, Exclusive, Update}
    };
    KInvariant(modeGranted < table.size() && modeRequested < table.size());
    return table[modeGranted][modeRequested];
 }  

 bool LockManager::IsShared(/* [in] */ LockMode::Enum mode)
 {
    // todo for now there is only one shared mode.
    return mode == LockMode::Enum::Shared;
 }

 void LockManager::OnServiceOpen()
 {
     OnServiceOpenAsync();
 }

 void LockManager::OnServiceClose()
 {
     OnServiceCloseAsync();
 }

 ktl::Task LockManager::OnServiceOpenAsync() noexcept
 {
     SetDeferredCloseBehavior(); // Close must wait for all APIs to finish

     try
     {
         Open();
     }
     catch (ktl::Exception const & e)
     {
         CompleteOpen(e.GetStatus());
     }

     CompleteOpen(STATUS_SUCCESS);
     co_return;
 }

 ktl::Task LockManager::OnServiceCloseAsync() noexcept
 {
     try
     {
         Close();
     }
     catch (ktl::Exception const & e)
     {
         CompleteClose(e.GetStatus());
     }

     CompleteClose(STATUS_SUCCESS);
     co_return;
 }

 void LockManager::Open()
 {
     //
     // Create lock hash tables and drain tasks.
     //
     for (std::uint32_t index = 0; index < lockHashTableCount_; index++)
     {
         LockHashTable::SPtr lockHashTableSPtr = nullptr;
         ktl::StatusCode status = LockHashTable::Create(GetThisAllocator(), lockHashTableSPtr);
         KInvariant(ktl::status::succeeded(status));

         lockHashTables_[index] = std::move(lockHashTableSPtr);
     }

     ktl::StatusCode status = ReaderWriterAsyncLock::Create(GetThisAllocator(), KTL_TAG_TEST, tableLockSPtr_);
     KInvariant(ktl::status::succeeded(status));

     //
     // Set the status of this lock manager to be open for business.
     //
     status_ = true;
 }

 void LockManager::Close()
 {
     for (std::uint32_t index = 0; index < lockHashTableCount_; index++)
     {
         ClearLocks(static_cast<std::uint32_t>(index));
     }

     for (auto const& lockHashTableSPtr : lockHashTables_)
     {

         //
         // Acquire first level lock.
         //
         lockHashTableSPtr->EnterWriteLock();

         //
         // Enumerate all entries.
         //
         for (auto const& [key, lockHashValueSPtr] : lockHashTableSPtr->entries_)
         {

             //
             // Lock each entry.
             //
             lockHashValueSPtr->EnterWriteLock();

             //
             // Fail out all waiters.
             //
             auto& resource = lockHashValueSPtr->ResourceControlBlock;
             for (auto const& lEntry : resource.WaitingQueue)
             {
                 //
                 // Internal state checks.
                 //
                 KInvariant(lEntry->GetStatus() == LockStatus::Enum::Pending);

                 lEntry->Waiter->SetResult(lEntry);
                 //
                 // Set the timed out lock status.
                 //
                 lEntry->SetStatus(LockStatus::Enum::Invalid);

                 //
                 // Stop the expiration timer for this waiter.
                 //
                 if (lEntry->StopExpire())
                 {
                     // todo: dispose entry
                     lEntry->Close();
                 }
             }

             //
             // Clear waiting queue.
             //
             resource.WaitingQueue.clear();

             for (auto const& wEntry : resource.GrantedList)
             {
                 wEntry->Close();
             }

             //
             // Unlock each entry.
             //
             lockHashValueSPtr->ExitWriteLock();
         }

         //
         //  Close the first level lock table.
         //
         lockHashTableSPtr->Close();

         //
         // Release first level lock.
         //
         lockHashTableSPtr->ExitWriteLock();
     }
 }
