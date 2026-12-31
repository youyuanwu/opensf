// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstddef>
#include <cstdint>

namespace Data
{
    namespace TStore
    {
        class Constants
        {
        public:
            // Temporary until Concurrent Dictionary is replaced by the actual implementation.
            static const std::uint32_t NumberOfBuckets = 64;

            //
            // Alignment for disk writes and reads.
            //
            static const std::uint32_t Alignment = 8;

            //
            // Constant bytes used for padding.
            // 
            static const std::byte BadFood[];

            //
            // Bad food Length.
            //
            static const std::uint32_t BadFoodLength = 4;

            static const std::uint32_t SerializedVersion = 1;

            static const std::uint32_t MaxRetryCount = 16;

            static const std::uint32_t StartingBackOffInMs = 8;

            // Max backoff in milliseconds.
            static const std::uint32_t MaxBackOffInMs = 4 * 1024;

            static const std::uint32_t InitialRecoveryComponentSize = 1024 << 3;
            
            //
            // Default number of delta components that can exist before checkpoint decides to consolidate.
            //
            static std::uint32_t const DefaultNumberOfDeltasTobeConsolidated = 3;

            static const std::int64_t ZeroLsn = 0;

            static const std::int64_t InvalidLsn = -1;

            static const std::int64_t InvalidTxnId = -1;
            static const std::uint64_t InvalidKeyHash = 0;

            // Default timeout for getting values in enumeration
            static const std::uint32_t EnumerationGetValueTimeoutSeconds = 4;

            // Default timeout for acquiring metadata table lock
            static const std::uint32_t MetadataTableLockTimeoutMilliseconds = 1000;

            // Metadata size for VersionedItem
            static const std::int64_t ValueMetadataSizeBytes = 24;

            // Used with rate performance counters and stopwatch
            static const std::uint64_t TicksPerSecond = 10'000'000;
        };
    }
}
