// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/RwLock.h"
#include <ratio>
#include <ktl.h>
#include <windows.h>
#include "Common/AssertWF.h"
#include "Common/CommonConfig.h"
#include "Common/Global.h"
#include "Common/IntegerTypes.h"
#include "Common/ProcessUtility.h"
#include "Common/StringLiteral.h"
#include "Common/TimeSpan.h"

import std;
import opensf.common.strings;
import opensf.common.tracing;

namespace Common
{
    using namespace std;

    StringLiteral const TraceAcquireExclusive("RwLock.AcquireExclusive");
    StringLiteral const TraceReleaseExclusive("RwLock.ReleaseExclusive");
    StringLiteral const TraceAcquireShared("RwLock.AcquireShared");
    StringLiteral const TraceReleaseShared("RwLock.ReleaseShared");

    void RwLockTracer::TraceLock(StringLiteral type, void* address, char const* lockName)
    {
        static auto const prefixes = []
        {
            auto result = make_global<vector<string>>();
            StringUtility::Split<string>(CommonConfig::GetConfig().LockTraceNamePrefix, *result, ",");
            return result;
        }();

        if (prefixes->empty())
        {
            Trace.WriteInfo(type, "{0}:{1}", address, lockName);
            return;
        }

        for (string const & prefix : *prefixes)
        {
            char const* p1 = lockName;
            char const* p2 = prefix.c_str();

            while (*p1++ == *p2++)
            {
                if (*p2 == 0)
                {
                    Trace.WriteInfo(type, "{0}:{1}", address, lockName);
                    return;
                }
            }
        }
    }

    _Acquires_exclusive_lock_(lock_)
    LOCKAPI RWLockBase::AcquireExclusive()
    {
        CheckOwners();
        lock_.lock();
        AddOwner();
    }

    _Releases_exclusive_lock_(lock_)
    LOCKAPI RWLockBase::ReleaseExclusive()
    {
        RemoveOwner();
        lock_.unlock();
    }

    _Acquires_shared_lock_(lock_)
    LOCKAPI RWLockBase::AcquireShared()
    {
        CheckOwners();
        lock_.lock_shared();
        AddOwner();
    }

    _Releases_shared_lock_(lock_)
    LOCKAPI RWLockBase::ReleaseShared()
    {
        RemoveOwner();
        lock_.unlock_shared();
    }

    void ConditionVariable::Sleep(TimeSpan timeout)
    {
        // The caller's AcquireMutexLock still owns the mutex after the wait.
        std::unique_lock lock(lock_, std::adopt_lock);
        KFinally([&lock] { lock.release(); });
        if (timeout == TimeSpan::MaxValue)
        {
            condition_.wait(lock);
        }
        else
        {
            using Ticks = std::chrono::duration<int64, std::ratio<1, TimeSpan::TicksPerSecond>>;
            condition_.wait_for(lock, Ticks(timeout.Ticks));
        }
    }
#ifdef DBG

    void RWLockBase::CheckOwners()
    {
        std::lock_guard<std::mutex> guard(ownerSetLock_);
        auto iter = owners_.find(ProcessUtility::GetThreadId());
        if (iter != owners_.end())
        {
            Common::Assert::CodingError("Trying to recursively acquire a RWLock");
        }
    }

    void RWLockBase::AddOwner()
    {
        std::lock_guard<std::mutex> guard(ownerSetLock_);
        owners_.insert(ProcessUtility::GetThreadId());
    }

    void RWLockBase::RemoveOwner()
    {
        std::lock_guard<std::mutex> guard(ownerSetLock_);
        auto count = owners_.erase(ProcessUtility::GetThreadId());
        if ( count != 1)
        {
            Common::Assert::CodingError("Trying to release a RWLock not acquired on this thread");
        }
    }

#endif
}
