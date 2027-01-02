// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
import opensf.ktl.logger;

namespace Data
{
    namespace Log
    {
        // Async ktl::Task result types for various Stream operations

        struct PhysicalLogStreamReadResults
        {
            KtlLogAsn ResultingAsn;
            std::uint32_t ResultingMetadataSize;
            std::uint64_t Version;
            KIoBuffer::SPtr ResultingMetadata;
            KIoBuffer::SPtr ResultingIoPageAlignedBuffer;
        };

        struct PhysicalLogStreamQueryRecordResults
        {
            std::uint64_t Version;
            KtlLogStream::RecordDisposition Disposition;
            std::uint32_t RecordSize;
            std::uint64_t DebugInfo1;
        };

        struct CurrentLogUsageInformation
        {
            std::uint32_t PercentageLogUsage;
        };
    }
}
