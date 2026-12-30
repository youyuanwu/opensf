// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <ktl.h>

namespace Data
{
    namespace Utilities
    {
        ktl::Awaitable<ktl::StatusCode>
        AcquireLock(/* [in] */ std::uint32_t allocationTag, /* [in] */ KAllocator& allocator, /* [in] */ KAsyncEvent& lock);
    }
}

#define AsyncLockBlock(lock) \
    auto __lockStatus = co_await Data::Utilities::AcquireLock(GetThisAllocationTag(), GetThisAllocator(), lock); \
    if (!ktl::status::succeeded(__lockStatus)) { co_return __lockStatus; } \
    KFinally([&] { lock.SetEvent(); });
