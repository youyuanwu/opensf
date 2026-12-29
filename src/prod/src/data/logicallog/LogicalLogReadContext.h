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
                std::int64_t readLocation,
                LogicalLogBuffer* readBuffer,
                LogicalLogReadTask* nextReadTask)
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
