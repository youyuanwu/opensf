// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace TStore
    {
        class CheckpointPerformanceCounterWriter : PerformanceCounterWriter
        {
            DENY_COPY(CheckpointPerformanceCounterWriter)
        public:
            CheckpointPerformanceCounterWriter(/* [in] */ StorePerformanceCountersSPtr & perfCounters);

            void StartMeasurement();

            void StopMeasurement();

            void ResetMeasurement();

            std::uint64_t UpdatePerformanceCounter(/* [in] */ std::uint64_t bytesWritten);

        private:
            Common::Stopwatch diskWriteWatch_;
        };
    }
}
