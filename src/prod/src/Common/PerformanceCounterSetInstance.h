// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <iosfwd>
#include <map>
#include <memory>
#include <vector>
#if !defined(PLATFORM_UNIX)
#include <windows.h>
#include <perflib.h>
#endif
#include "Common/macro.h"
#include "Common/PerformanceCounter.h"
#include "Common/PerformanceCounterData.h"
#include "Common/Win32Types.h"

namespace Common
{
    class PerformanceCounterSet;

    class PerformanceCounterSetInstance
    {
        DENY_COPY(PerformanceCounterSetInstance)

    public:
        PerformanceCounterSetInstance(std::shared_ptr<PerformanceCounterSet> const & PerformanceCounterSet, std::wstring const & instanceName, bool allocateCounterMemory);
        ~PerformanceCounterSetInstance(void);

        PerformanceCounterData & GetCounter(PerformanceCounterId id);

        SfResult SetCounterRefValue(PerformanceCounterId id, void *addr);

    private:

#if !defined(PLATFORM_UNIX)
        PPERF_COUNTERSET_INSTANCE counterSetInstance_ = nullptr;
#endif

        std::shared_ptr<PerformanceCounterSet> counterSet_;
        
        std::map<PerformanceCounterId, PerformanceCounterData *> counterIdToCounterData_;

        std::vector<PerformanceCounterData> counterData_;

        bool allocateCounterMemory_;
    };

    typedef std::shared_ptr<PerformanceCounterSetInstance> PerformanceCounterSetInstanceSPtr;
}
