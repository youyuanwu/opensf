// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace Utilities
    {
        //
        // Helper method to convert Com based operation data to KTL based OperationData
        // used during secondary copy/replication pump code path
        //
        class ComProxyOperationData
        {
        public:

            // Copies the memory from the native buffers to a ktl based OperationData
            // TODO: We could avoid the copy in the future
            static ktl::StatusCode Create(
                std::uint32_t count,
                FABRIC_OPERATION_DATA_BUFFER const * const buffers,
                KAllocator & allocator,
                OperationData::CSPtr & result);
        };
    }
}
