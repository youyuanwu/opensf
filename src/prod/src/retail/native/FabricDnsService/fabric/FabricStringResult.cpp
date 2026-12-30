// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "DnsComTypes.h"
#include "FabricStringResult.h"

using namespace DNS;

/*static*/
void FabricStringResult::Create(
    FabricStringResult::SPtr& spResult,
    KAllocator& allocator,
    KStringView strAddress
    )
{
    spResult = _new(TAG, allocator) FabricStringResult(strAddress);
    KInvariant(spResult != nullptr);
}

FabricStringResult::FabricStringResult(
    KStringView strAddress
    ) : _strAddress(strAddress)
{
}

FabricStringResult::~FabricStringResult()
{
}

LPCWSTR FabricStringResult::get_String()
{
    return static_cast<LPCWSTR>(_strAddress);
}
