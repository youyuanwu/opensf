// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "DnsComTypes.h"
#include "FabricAsyncOperationCallback.h"

import std;

using namespace DNS;

/*static*/
void FabricAsyncOperationCallback::Create(
    /* [out] */ FabricAsyncOperationCallback::SPtr& spContext,
    /* [in] */ KAllocator& allocator
    )
{
    spContext = _new(TAG, allocator) FabricAsyncOperationCallback();
    KInvariant(spContext != nullptr);
}

FabricAsyncOperationCallback::FabricAsyncOperationCallback(
    ) : _event(false)
{
}

FabricAsyncOperationCallback::~FabricAsyncOperationCallback()
{
}

void FabricAsyncOperationCallback::Invoke(
    /* [in] */ IFabricAsyncOperationContext *context
    )
{
    (void)context;

    _event.Set();
}

bool FabricAsyncOperationCallback::Wait(
    /* [in] */ std::uint32_t timeoutInMilliseconds
    )
{
    Common::ErrorCode error = _event.Wait(timeoutInMilliseconds);
    if (error.IsSuccess())
    {
        return true;
    }

    return false;
}
