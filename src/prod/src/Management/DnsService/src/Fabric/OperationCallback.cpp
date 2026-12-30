// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "DnsServiceTypes.h"
#include "DnsComImports.h"
#include "OperationCallback.h"

import std;

using namespace DNS;

/*static*/
void OperationCallback::Create(
    /* [out] */ OperationCallback::SPtr& spCallback,
    /* [in] */ KAllocator& allocator,
    /* [in] */ FabricAsyncOperationCallback callback
    )
{
    spCallback = _new(TAG, allocator) OperationCallback(callback);
    KInvariant(spCallback != nullptr);
}

OperationCallback::OperationCallback(
    /* [in] */ FabricAsyncOperationCallback callback
) : _callback(callback)
{
}

OperationCallback::~OperationCallback()
{
}

void OperationCallback::Invoke(
    /* [in][optional] */ IFabricAsyncOperationContext *context
    )
{
    _callback(context);
}
