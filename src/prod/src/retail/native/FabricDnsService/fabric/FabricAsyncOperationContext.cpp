// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "DnsComTypes.h"
#include "FabricAsyncOperationContext.h"

using namespace DNS;

/*static*/
void FabricAsyncOperationContext::Create(
    /* [out] */ FabricAsyncOperationContext::SPtr& spContext,
    /* [in] */ KAllocator& allocator,
    /* [in] */ IFabricAsyncOperationCallback* pCallback
    )
{
    spContext = _new(TAG, allocator) FabricAsyncOperationContext(pCallback);
    KInvariant(spContext != nullptr);
}

FabricAsyncOperationContext::FabricAsyncOperationContext(
    /* [in] */ IFabricAsyncOperationCallback* pCallback
    ) : _spCallback(pCallback),
    _fIsCompleted(false),
    _fCompletedSync(false)
{
}

FabricAsyncOperationContext::~FabricAsyncOperationContext()
{
}

HRESULT FabricAsyncOperationContext::get_Callback(
    /* [out] */ IFabricAsyncOperationCallback **callback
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
