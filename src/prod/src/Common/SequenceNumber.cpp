// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/SequenceNumber.h"

#include <atomic>
#include "Common/DateTime.h"
#include "Common/IntegerTypes.h"

namespace Common
{
    int64 SequenceNumber::GetNext()
    {
        static std::atomic<int64> lastTimeStamp{0};
        auto const now = DateTime::Now().Ticks;
        auto previous = lastTimeStamp.load();
        for (;;)
        {
            auto next = now > previous ? now : previous + 1;
            if (lastTimeStamp.compare_exchange_weak(previous, next))
            {
                return next;
            }
        }
    }
}
