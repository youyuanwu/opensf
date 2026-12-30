// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace TStore
    {
        class CopyPerformanceCounterWriter : PerformanceCounterWriter
        {
            DENY_COPY(CopyPerformanceCounterWriter)
        public:
            CopyPerformanceCounterWriter(/* [in] */ StorePerformanceCountersSPtr & perfCounters);

            __declspec(property(get = get_AvgDiskTransferBytesPerSec)) std::uint64_t AvgDiskTransferBytesPerSec;
            std::uint64_t get_AvgDiskTransferBytesPerSec() const
            {
                return GetBytesPerSecond(
                    totalDiskTransferBytes_ + deltaDiskTransferBytes_,
                    totalDiskTransferTicks_ + static_cast<std::uint64_t>(diskTransferWatch_.ElapsedTicks));
            }

            void StartMeasurement();

            void StopMeasurement(/* [in] */ std::uint32_t bytesTransferred = 0);

            void UpdatePerformanceCounter();

        private:
            static std::uint64_t GetBytesPerSecond(/* [in] */ std::uint64_t bytes, /* [in] */ std::uint64_t ticks);

            static std::uint64_t const DiskTransferBytesThreshold;
            std::uint64_t totalDiskTransferBytes_;
            std::uint64_t totalDiskTransferTicks_;
            std::uint64_t deltaDiskTransferBytes_;
            Common::Stopwatch diskTransferWatch_;
        };
    }
}
