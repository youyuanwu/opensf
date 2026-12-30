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
    OperationCallback::SPtr& spCallback,
    KAllocator& allocator,
    FabricAsyncOperationCallback callback
    )
{
    spCallback = _new(TAG, allocator) OperationCallback(callback);
    KInvariant(spCallback != nullptr);
}

OperationCallback::OperationCallback(
    FabricAsyncOperationCallback callback
) : _callback(callback)
{
}

OperationCallback::~OperationCallback()
{
}

void OperationCallback::Invoke(
    IFabricAsyncOperationContext *context
    )
{
    _callback(context);
}
