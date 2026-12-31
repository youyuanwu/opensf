// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstddef>
namespace Data
{
    namespace Utilities
    {
        class OperationData;

        class CRC64
        {
        public:
            static std::uint64_t ToCRC64(
                /* [in] */ KBuffer const & buffer,
                /* [in] */ std::uint32_t offset,
                /* [in] */ std::uint32_t count);

            static std::uint64_t ToCRC64(
                /* [in] */ std::byte const value[],
                /* [in] */ std::uint32_t offset,
                /* [in] */ std::uint32_t count);

            static std::uint64_t ToCRC64(
                /* [in] */ OperationData const & operationData,
                /* [in] */ std::uint32_t offset,
                /* [in] */ std::uint32_t count);

            static std::uint64_t ToCRC64(
                /* [in] */ KArray<KSharedPtr<const OperationData>> const & operationDataArray,
                /* [in] */ std::uint32_t offset,
                /* [in] */ std::uint32_t count);
        };
    }
}
