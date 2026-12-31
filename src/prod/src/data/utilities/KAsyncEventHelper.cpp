// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "KAsyncEventHelper.h"

import std;

ktl::Awaitable<ktl::StatusCode>
Data::Utilities::AcquireLock(/* [in] */ std::uint32_t allocationTag, /* [in] */ KAllocator& allocator, /* [in] */ KAsyncEvent& lock)
{
    KAsyncEvent::WaitContext::SPtr lockWaitContext;

    auto status = lock.CreateWaitContext(allocationTag, allocator, lockWaitContext);
    if (!ktl::status::succeeded(status))
    {
        co_return status;
    }

    status = co_await lockWaitContext->StartWaitUntilSetAsync(nullptr);
    if (!ktl::status::succeeded(status))
    {
        co_return status;
    }

    co_return STATUS_SUCCESS;
}
