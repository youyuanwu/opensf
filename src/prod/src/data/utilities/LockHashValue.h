// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <mutex>

namespace Data
{
   namespace Utilities
   {
      class LockHashValue : public KObject<LockHashValue>, public KShared<LockHashValue>
      {
         K_FORCE_SHARED(LockHashValue)

      public:
         static ktl::StatusCode
            Create(
               /* [in] */ KAllocator& allocator,
               /* [out] */ LockHashValue::SPtr& result);

         LockResourceControlBlock ResourceControlBlock;

         void EnterWriteLock();
         void ExitWriteLock();
         void EnterReadLock();
         void ExitReadLock();
         void Close();

      private:
         std::mutex lock_;
      };
   }
}

