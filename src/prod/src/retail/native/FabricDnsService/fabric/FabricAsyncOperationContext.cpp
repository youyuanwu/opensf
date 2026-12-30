// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "DnsComTypes.h"
#include "FabricAsyncOperationContext.h"

using namespace DNS;

/*static*/
void FabricAsyncOperationContext::Create(
    FabricAsyncOperationContext::SPtr& spContext,
    KAllocator& allocator,
    IFabricAsyncOperationCallback* pCallback
    )
{
    spContext = _new(TAG, allocator) FabricAsyncOperationContext(pCallback);
    KInvariant(spContext != nullptr);
}

FabricAsyncOperationContext::FabricAsyncOperationContext(
    IFabricAsyncOperationCallback* pCallback
    ) : _spCallback(pCallback),
    _fIsCompleted(false),
    _fCompletedSync(false)
{
}

FabricAsyncOperationContext::~FabricAsyncOperationContext()
{
}

HRESULT FabricAsyncOperationContext::get_Callback(
    IFabricAsyncOperationCallback **callback
    )
{
    ComPointer<IFabricAsyncOperationCallback> spCallback = _spCallback;
    *callback = spCallback.Detach();

    return S_OK;
}

HRESULT FabricAsyncOperationContext::Cancel(void)
{
    return S_OK;
}
