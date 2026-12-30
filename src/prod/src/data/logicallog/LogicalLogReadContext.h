// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace Log
    {
        struct LogicalLogReadContext
        {
            LogicalLogReadContext() : LogicalLogReadContext(0, nullptr, nullptr)
            {
            }

            LogicalLogReadContext(
                /* [in] */ std::int64_t readLocation,
                /* [in][optional] */ LogicalLogBuffer* readBuffer,
                /* [in][optional] */ LogicalLogReadTask* nextReadTask)
                : ReadLocation(readLocation)
                , ReadBuffer(readBuffer)
                , NextReadTask(nextReadTask)
            {
            }

            std::int64_t ReadLocation;
            LogicalLogBuffer::SPtr ReadBuffer;
            LogicalLogReadTask::SPtr NextReadTask;
        };
    }
}
