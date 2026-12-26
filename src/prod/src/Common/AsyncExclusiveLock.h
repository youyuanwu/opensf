// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <list>
#include <memory>
#include <stddef.h>
#include <windows.h>
#include "Common/AsyncOperationFwd.h"
#include "Common/Atomics.h"
#include "Common/ErrorCode.h"
#include "Common/macro.h"
#include "Common/RwLock.h"

namespace Common
{
    class TimeSpan;

    class LockAsyncOperation;

    class AsyncExclusiveLock
    {
        DENY_COPY(AsyncExclusiveLock);
    public:
        AsyncExclusiveLock();

        Common::AsyncOperationSPtr BeginAcquire(
            Common::TimeSpan timeout,
            Common::AsyncCallback const & callback,
            Common::AsyncOperationSPtr const & root); 

        Common::ErrorCode EndAcquire(Common::AsyncOperationSPtr const & lockOperation);

        void Release(Common::AsyncOperationSPtr const & operation);

        // Pending operations need to be managed by the user
        void IncrementPendingOperations();

        LONG DecrementPendingOperations();

        size_t Test_GetListSize() { return operationQueue_.size(); }

    private:
        std::list<std::shared_ptr<LockAsyncOperation>> operationQueue_;
        Common::RwLock operationQueueLock_;
        Common::atomic_long pendingOperationCount_;
    };

    typedef std::shared_ptr<AsyncExclusiveLock> AsyncExclusiveLockSPtr;
}
