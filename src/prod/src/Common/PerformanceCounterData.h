// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <atomic>
#include "Common/PerformanceCounter.h"

namespace Common
{
    struct PerformanceCounterData
    {
        // Perflib registers the address of the integer, not an atomic wrapper.
        alignas(std::atomic_ref<PerformanceCounterValue>::required_alignment) PerformanceCounterValue RawValue;

        inline void Increment()
        {
            std::atomic_ref(RawValue).fetch_add(1);
        }

        inline void Decrement()
        {
            std::atomic_ref(RawValue).fetch_sub(1);
        }

        inline void IncrementBy(PerformanceCounterValue value)
        {
            std::atomic_ref(RawValue).fetch_add(value);
        }

        __declspec(property(get=get_Value, put=set_Value)) PerformanceCounterValue Value;
        
        inline PerformanceCounterValue get_Value()
        {
            return std::atomic_ref(RawValue).load();
        }

        inline PerformanceCounterValue set_Value(PerformanceCounterValue value)
        {
            return std::atomic_ref(RawValue).exchange(value);
        }
    };
}

