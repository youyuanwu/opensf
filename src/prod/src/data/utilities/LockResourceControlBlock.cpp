// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "LockTypes.h"

import std;

using namespace Data::Utilities;

ktl::StatusCode LockResourceControlBlock::AddGranted(LockControlBlock::SPtr const& request)
{
   try { GrantedList.push_back(request); }
   catch (std::bad_alloc const&) { return STATUS_INSUFFICIENT_RESOURCES; }
   return STATUS_SUCCESS;
}

ktl::StatusCode LockResourceControlBlock::Enqueue(LockControlBlock::SPtr const& request)
{
   // Upgrades precede ordinary waiters, with FIFO order within each group.
   auto position = WaitingQueue.end();
   if (request->IsUgraded())
   {
      position = std::find_if(WaitingQueue.begin(), WaitingQueue.end(),
         [](auto const& waiter) { return !waiter->IsUgraded(); });
   }
   try { WaitingQueue.insert(position, request); }
   catch (std::bad_alloc const&) { return STATUS_INSUFFICIENT_RESOURCES; }
   return STATUS_SUCCESS;
}

LockControlBlock::SPtr LockResourceControlBlock::FindGranted(std::int64_t owner) const
{
   for (auto const& request : GrantedList)
   {
      if (request->GetOwner() == owner) return request;
   }
   return nullptr;
}

bool LockResourceControlBlock::IsSingleLockOwnerGranted(/* [in] */ std::int64_t owner) const
{
   if (owner < 0)
   {
      if (GrantedList.empty()) return false;
      owner = GrantedList.front()->GetOwner();
   }

   return std::all_of(GrantedList.begin(), GrantedList.end(),
      [owner](auto const& request) { return request->GetOwner() == owner; });
}
