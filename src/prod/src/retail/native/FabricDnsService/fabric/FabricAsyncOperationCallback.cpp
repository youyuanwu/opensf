// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "DnsComTypes.h"
#include "FabricAsyncOperationCallback.h"

using namespace DNS;

/*static*/
void FabricAsyncOperationCallback::Create(
    FabricAsyncOperationCallback::SPtr& spContext,
    KAllocator& allocator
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
    IFabricAsyncOperationContext *context
    )
{
    (void)context;

    _event.Set();
}

bool FabricAsyncOperationCallback::Wait(
    ULONG timeoutInMilliseconds
    )
{
    Common::ErrorCode error = _event.Wait(timeoutInMilliseconds);
    if (error.IsSuccess())
    {
        return true;
    }

    return false;
}
