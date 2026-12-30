// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "AllocationTags.h"
#include "LockTypes.h"

import std;

using namespace ktl;
using namespace Data::Utilities;

AsyncLock::AsyncLock()
    : KObject()
    , KShared()
    , lock_(GetThisKtlSystem())
{
}

AsyncLock::~AsyncLock()
{
}

ktl::StatusCode AsyncLock::Create(
    /* [in] */ KAllocator& allocator,
    /* [in] */ std::uint32_t tag,
    /* [out] */ AsyncLock::SPtr & result) noexcept
{
    AsyncLock::SPtr pointer = _new(tag, allocator) AsyncLock();

    if (!pointer)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    if (!ktl::status::succeeded(pointer->Status()))
    {
        return pointer->Status();
    }

    result = std::move(pointer);
    return STATUS_SUCCESS;
}

Awaitable<bool> AsyncLock::AcquireAsync(/* [in] */ Common::TimeSpan const & timeout) noexcept
{
    Awaitable<void> locker = lock_.AcquireAsync();

    // When no contention, this is the fast case where lock is already acquired
    if (locker.IsReady())
    {
        co_await locker;
        co_return true;
    }

    // Slow case where there is contention
    KTimer::SPtr timer;
    ktl::StatusCode status = KTimer::Create(timer, GetThisAllocator(), 'LYSA');
    std::uint32_t uintTimeout = 0;

    if (!ktl::status::succeeded(status))
    {
        ToTaskAndRelease(locker);
        co_return false;
    }

    // Timeout is too big
    if (timeout.TotalPositiveMilliseconds() > UINT32_MAX)
    {
        uintTimeout = UINT32_MAX;
    }
    else
    {
        uintTimeout = static_cast<std::uint32_t>(timeout.TotalPositiveMilliseconds());
    }

    Awaitable<ktl::StatusCode> timeoutTask = timer->StartTimerAsync(uintTimeout, nullptr);
    
    co_await EitherReady(GetThisKtlSystem(), locker, timeoutTask);

    // If lock was acquired successfully, cancel the timer and return true
    if (locker.IsReady())
    {
        timer->Cancel();
        ToTask(timeoutTask);
        co_await locker;
        co_return true;
    }

    // If timeout happened, await the lock and release it immediately
    ToTaskAndRelease(locker);

    ASSERT_IFNOT(timeoutTask.IsReady(), "Timeout task must be ready");
    co_await timeoutTask;
    co_return false;
}

void AsyncLock::ReleaseLock() noexcept
{
    lock_.Release();
}
