// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace StateManager
    {
        class Constants
        {
        public:
            static constexpr std::int64_t StateManagerId = INT64_MIN;
            static const KUriView StateManagerName;
            static std::int64_t const EmptyStateProviderId = 0L;
            static std::int64_t const InvalidStateProviderId = 0L;

            static std::int64_t const InvalidTransactionId = -1L;
            
            // Temporary until Concurrent Dictionary becomes auto re-partitioning.
            static std::uint32_t const NumberOfBuckets = 1031;

            static std::int32_t const CurrentVersion = 1;

            static std::uint32_t const KHashTableSaturationUpperLimit = 60;
            static std::uint32_t const KHashTableSaturationLowerLimit = 5;

            /// <summary>
            /// Max time a RemoveUnreferencedStateProviders should take.
            /// </summary>
            static std::int64_t const MaxRemoveUnreferencedStateProvidersTime = 1000 * 30;
        };
    }
}
