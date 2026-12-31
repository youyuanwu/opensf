// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include "Common/LogLevel.h"
#include "Common/TraceEventWriter.h"
#include "Common/TraceTaskCodes.h"

namespace Common
{
    class AsyncExclusiveLockEventSource
    { 
    public:
        Common::TraceEventWriter<std::uint64_t> BeginLockAcquire;
        Common::TraceEventWriter<std::uint64_t> EndLockAcquireSuccess;
        Common::TraceEventWriter<std::uint64_t> EndLockAcquireTimeout;
        Common::TraceEventWriter<std::uint64_t> LockRelease;

        AsyncExclusiveLockEventSource()
          : BeginLockAcquire(Common::TraceTaskCodes::AsyncExclusiveLock, 4, "BeginLockAcquire", Common::LogLevel::Noise
          , "{0}: Begin acquire lock"
          , "lockOperationPtr")
          , EndLockAcquireSuccess(Common::TraceTaskCodes::AsyncExclusiveLock, 5, "EndLockAcquireSuccess", Common::LogLevel::Noise
          , "{0}: Lock acquired successfully"
          , "lockOperationPtr")
          , EndLockAcquireTimeout(Common::TraceTaskCodes::AsyncExclusiveLock, 6, "EndLockAcquireTimeout", Common::LogLevel::Noise
          , "{0}: Lock acquisition timed out"
          , "lockOperationPtr")
          , LockRelease(Common::TraceTaskCodes::AsyncExclusiveLock, 7, "LockRelease", Common::LogLevel::Noise
          , "{0}: Released lock"
          , "lockOperationPtr")
        {
        }  
    };
}
