// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <vector>

namespace Data
{
   namespace Utilities
   {
      struct LockResourceControlBlock
      {
         LockMode::Enum LockModeGranted = LockMode::Free;
         std::vector<LockControlBlock::SPtr> GrantedList;
         std::vector<LockControlBlock::SPtr> WaitingQueue;

         NTSTATUS AddGranted(LockControlBlock::SPtr const& request);
         NTSTATUS Enqueue(LockControlBlock::SPtr const& request);
         LockControlBlock::SPtr FindGranted(LONG64 owner) const;
         bool IsSingleLockOwnerGranted(LONG64 owner) const;
         bool HasClients() const { return !GrantedList.empty() || !WaitingQueue.empty(); }
      };
   }
}
