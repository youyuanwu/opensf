// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace Utilities
    {
        class OperationData;

        class CRC64
        {
        public:
            static std::uint64_t ToCRC64(
                KBuffer const & buffer,
                std::uint32_t offset,
                std::uint32_t count);

            static std::uint64_t ToCRC64(
                std::uint8_t const value[],
                std::uint32_t offset,
                std::uint32_t count);

            static std::uint64_t ToCRC64(
                OperationData const & operationData,
                std::uint32_t offset,
                std::uint32_t count);

            static std::uint64_t ToCRC64(
                KArray<KSharedPtr<const OperationData>> const & operationDataArray,
                std::uint32_t offset,
                std::uint32_t count);
        };
    }
}
