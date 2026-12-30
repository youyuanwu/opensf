// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "AllocationTags.h"
#include "UtilityBase.h"
#include "IntComparer.h"
#include "LongComparer.h"

import std;

using namespace Data;
using namespace Data::Utilities;

LongComparer::LongComparer()
{
}

LongComparer::~LongComparer()
{
}

ktl::StatusCode LongComparer::Create(
    /* [in] */ KAllocator & allocator,
    /* [out] */ LongComparer::SPtr & result)
{
    result = _new(INT_COMPARER_TAG, allocator) LongComparer();

    if (!result)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    return STATUS_SUCCESS;
}

int LongComparer::Compare(/* [in] */ const std::int64_t& x, /* [in] */ const std::int64_t& y) const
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
