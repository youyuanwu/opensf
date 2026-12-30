// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "AllocationTags.h"
#include "LockTypes.h"

import std;
#define LOCKCONTROLBLOCK_TAG 'klBL'

using namespace Data::Utilities;

LockControlBlock::LockControlBlock(
   /* [in] */ LockManager& lockManager,
   /* [in] */ std::int64_t owner,
   /* [in] */ std::uint64_t resourceNameHash,
   /* [in] */ LockMode::Enum mode,
   /* [in] */ Common::TimeSpan timeout,
   /* [in] */ LockStatus::Enum status,
   /* [in] */ bool isUpgraded)
: lockManagerSPtr_(&lockManager),
lockOwner_(owner),
lockResourceNameHash_(resourceNameHash),
lockMode_(mode),
timeOut_(timeout),
lockStatus_(status),
waiterSPtr_(nullptr),
isUpgradedLock_(isUpgraded),
count_(1),
timerSPtr_(nullptr)
{
}

LockControlBlock::~LockControlBlock()
{
}

ktl::StatusCode LockControlBlock::Create(
   /* [in] */ LockManager& lockManager,
   /* [in] */ std::int64_t owner,
   /* [in] */ std::uint64_t resourceNameHash,
   /* [in] */ LockMode::Enum mode,
   /* [in] */ Common::TimeSpan timeout,
   /* [in] */ LockStatus::Enum status,
   /* [in] */ bool isUpgraded,
   /* [in] */ KAllocator& allocator,
   /* [out] */ LockControlBlock::SPtr& result)
{
   result = _new(LOCKCONTROLBLOCK_TAG, allocator) LockControlBlock(
      //traceType,
      lockManager,
      owner,
      resourceNameHash,
      mode,
      timeout,
      status,
      isUpgraded);

   if (result == nullptr)
   {
      return STATUS_INSUFFICIENT_RESOURCES;
   }

   if (!ktl::status::succeeded(result->Status()))
   {
      // Null Result while fetching failure status with no extra AddRefs or Releases
      return (SPtr(std::move(result)))->Status();
   }

   return STATUS_SUCCESS;
}

std::int64_t LockControlBlock::GetOwner() const
{
   return lockOwner_;
}

LockMode::Enum LockControlBlock::GetLockMode() const
{
   return lockMode_;
}

Common::TimeSpan LockControlBlock::GetTimeOut() const
{
   return timeOut_;
}

LockStatus::Enum LockControlBlock::GetStatus() const
{
   return lockStatus_;
}

void LockControlBlock::SetStatus(/* [in] */ LockStatus::Enum lockStatus)
{
   lockStatus_ = lockStatus;
}

std::int64_t LockControlBlock::GetGrantedTime() const
{
   return grantTime_;
}

std::uint32_t LockControlBlock::GetCount() const
{
   return count_;
}

bool LockControlBlock::IsUgraded() const
{
   return isUpgradedLock_;
}

KSharedPtr<LockManager> LockControlBlock::GetLockManager() const
{
   return lockManagerSPtr_;
}

void LockControlBlock::SetGrantedTime(/* [in] */ std::int64_t value)
{
   grantTime_ = value;
}

void LockControlBlock::StartExpire()
{
    if (timeOut_ != Common::TimeSpan::MaxValue)
    {
        ktl::StatusCode status = KTimer::Create(timerSPtr_, GetThisAllocator(), LOCKCONTROLBLOCK_TAG);
        THROW_ON_FAILURE(status);

        KAsyncContextBase::CompletionCallback callback;
        callback.Bind(this, &LockControlBlock::Expire);
        this->AddRef();
        timerSPtr_->StartTimer(static_cast<std::uint32_t>(timeOut_.TotalMilliseconds()), nullptr, callback);
    }
}

bool LockControlBlock::StopExpire()
{
   if (timerSPtr_ != nullptr)
   {
      bool success = timerSPtr_->Cancel();
      if (success)
      {
         return true;
      }

      return false;
   }

   return true;
}

void LockControlBlock::Close()
{
    waiterSPtr_ = nullptr;
}

void LockControlBlock::Expire(
   /* [in] */ KAsyncContextBase* const,
   /* [in] */ KAsyncContextBase& context)
{
    // Check only on debug builds.
    KAssert(&context == timerSPtr_.RawPtr());
    if (context.Status() != STATUS_CANCELLED)
    {
        ASSERT_IFNOT(lockManagerSPtr_ != nullptr, "lockManagerSPtr_ != nullptr");
        lockManagerSPtr_->ExpireLock(*this);
    }

   this->Release();
}



