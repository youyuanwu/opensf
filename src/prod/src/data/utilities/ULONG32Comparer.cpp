// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "AllocationTags.h"
#include "UtilityBase.h"
#include "IntComparer.h"
#include "ULONG32Comparer.h"

import std;

using namespace Data;
using namespace Data::Utilities;

ULONG32Comparer::ULONG32Comparer()
{
}

ULONG32Comparer::~ULONG32Comparer()
{
}

ktl::StatusCode ULONG32Comparer::Create(
    /* [in] */ KAllocator & allocator,
    /* [out] */ ULONG32Comparer::SPtr & result)
{
    result = _new(INT_COMPARER_TAG, allocator) ULONG32Comparer();

    if (!result)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    return STATUS_SUCCESS;
}

int ULONG32Comparer::Compare(/* [in] */ const std::uint32_t& x, /* [in] */ const std::uint32_t& y) const
{
    if (x < y)
    {
        return -1;
    }
    else if (x > y)
    {
        return 1;
    }
    else
    {
        return 0;
    }
}

std::uint32_t ULONG32Comparer::HashFunction(const std::uint32_t & key)
{
    return key;
}
