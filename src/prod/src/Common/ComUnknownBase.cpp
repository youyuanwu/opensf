// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ComUnknownBase.h"
#include <windows.h>
#include "Common/AssertWF.h"

namespace Common
{
    ComUnknownBase::ComUnknownBase() = default;

    ComUnknownBase::~ComUnknownBase()
    {
        ASSERT_IF(refCount_.load() != 0, "ComUnknownBase: Destructed with non-zero ref-count.");
    }

    ULONG ComUnknownBase::BaseAddRef(void)
    {
        ULONG result = ++refCount_;
        ASSERT_IF(result == 1, "Cannot AddRef() on a released object");
        return result;
    }

    ULONG ComUnknownBase::BaseTryAddRef(void)
    {
        ULONG current = refCount_.load();
        while (current != 0)
        {
            if (refCount_.compare_exchange_weak(current, current + 1))
            {
                return current + 1;
            }
        }
        return 0;
    }

    ULONG ComUnknownBase::BaseRelease(void)
    {
        ULONG const refCount = --refCount_;

        // Ensure we do not decrement a 0 ref count.
        const ULONG MinusOneULONG = static_cast<ULONG>(0) - static_cast<ULONG>(1);
        ASSERT_IF(refCount == MinusOneULONG, "ComUnknownBase: Too many calls to Release.");

        if (refCount == 0)
        {
            delete this;
        }

        return refCount;
    }
}
