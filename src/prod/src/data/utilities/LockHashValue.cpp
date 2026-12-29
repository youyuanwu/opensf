// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "AllocationTags.h"
#include "LockTypes.h"

import std;
import opensf.common.tracing;
#define LOCKHASHVALUE_TAG 'lvHL'

using namespace Data::Utilities;

LockHashValue::LockHashValue()
{
   // Keep the former KArray headroom so small waiter batches need no allocation on release.
   constexpr std::size_t initialCapacity = 16;
   try
   {
      ResourceControlBlock.GrantedList.reserve(initialCapacity);
      ResourceControlBlock.WaitingQueue.reserve(initialCapacity);
   }
   catch (std::bad_alloc const&)
   {
      SetConstructorStatus(STATUS_INSUFFICIENT_RESOURCES);
   }
}

LockHashValue::~LockHashValue()
{
}

NTSTATUS LockHashValue::Create(
   __in KAllocator& allocator,
   __out LockHashValue::SPtr& result)
{
   result = _new(LOCKHASHVALUE_TAG, allocator) LockHashValue();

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

void LockHashValue::EnterWriteLock()
{
   lock_.lock();
}

void LockHashValue::ExitWriteLock()
{
   lock_.unlock();
}

void LockHashValue::EnterReadLock()
{
   lock_.lock();
}

void LockHashValue::ExitReadLock()
{
   lock_.unlock();
}

void LockHashValue::Close()
{

}
