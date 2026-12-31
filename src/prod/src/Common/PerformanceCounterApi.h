// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "Common/Win32Types.h"

namespace ManagedPerformanceCounter
{
    typedef struct _FABRIC_COUNTER_INITIALIZER
    {
        unsigned int CounterId;
        unsigned int BaseCounterId;
        Common::Win32ULong CounterType;
        wchar_t const * CounterName;
        wchar_t const * CounterDescription;
    } FABRIC_COUNTER_INITIALIZER, *PFABRIC_COUNTER_INITIALIZER;

    typedef struct _FABRIC_COUNTER_SET_INITIALIZER
    {
        wchar_t const * CounterSetId;
        wchar_t const * CounterSetName;
        wchar_t const * CounterSetDescription;
        Common::Win32ULong CounterSetInstanceType;
        Common::Win32ULong NumCountersInSet;
        PFABRIC_COUNTER_INITIALIZER Counters;
    } FABRIC_COUNTER_SET_INITIALIZER, *PFABRIC_COUNTER_SET_INITIALIZER;
}
