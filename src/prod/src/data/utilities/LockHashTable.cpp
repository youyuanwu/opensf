// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "AllocationTags.h"
#include "LockTypes.h"

import std;
import opensf.common.formatting;
#define LOCKHASHTABLE_TAG 'ltHL'

using namespace Data::Utilities;

LockHashTable::LockHashTable() = default;

LockHashTable::~LockHashTable()
{
}

ktl::StatusCode LockHashTable::Create(
   /* [in] */ KAllocator& allocator,
   /* [out] */ LockHashTable::SPtr& result)
{
   result = _new(LOCKHASHTABLE_TAG, allocator) LockHashTable();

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

void LockHashTable::EnterWriteLock()
{
   lockHashTableLock_.lock();
}

void LockHashTable::ExitWriteLock()
{
   lockHashTableLock_.unlock();
}

void LockHashTable::EnterReadLock()
{
   lockHashTableLock_.lock_shared();
}

void LockHashTable::ExitReadLock()
{
   lockHashTableLock_.unlock_shared();
}

void LockHashTable::IncrementEmptyLocksCount()
{
    ++emptyLocksCount_;
}

void LockHashTable::DecrementEmptyLocksCount()
{
    auto count = --emptyLocksCount_;
    ASSERT_IFNOT(count >= 0, "Invalid count={0}", count);
}

void LockHashTable::Close()
{
   entries_.clear();
}
