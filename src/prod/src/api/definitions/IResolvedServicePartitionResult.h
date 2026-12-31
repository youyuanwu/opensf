// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

#include <cstdint>

namespace Api
{
    class IResolvedServicePartitionResult
    {
    public:
        ~IResolvedServicePartitionResult() {};

        virtual Common::ErrorCode GetPartition(
            /* [in][out] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_RESOLVED_SERVICE_PARTITION & resolvedServicePartition) = 0;

        virtual Reliability::ServiceReplicaSet const& GetServiceReplicaSet() = 0;
        virtual Common::ErrorCode CompareVersion(IResolvedServicePartitionResultPtr other, Common::Win32Long *result) = 0;
        virtual Common::ErrorCode GetFMVersion(std::int64_t *value) = 0;
        virtual Common::ErrorCode GetGeneration(std::int64_t *value) = 0;
    };
}
