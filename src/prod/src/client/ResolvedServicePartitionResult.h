// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

#include <cstdint>

namespace Client
{
    class ResolvedServicePartitionResult
        : public Api::IResolvedServicePartitionResult
        , public Common::ComponentRoot
    {
        DENY_COPY(ResolvedServicePartitionResult)
    public:

        ResolvedServicePartitionResult(/* [in] */ Naming::ResolvedServicePartitionSPtr &rsp);
        ResolvedServicePartitionResult(/* [in] */ Naming::ResolvedServicePartitionSPtr &&rsp);

        __declspec(property(get=get_RSP)) Naming::ResolvedServicePartitionSPtr const & ResolvedServicePartition;
        Naming::ResolvedServicePartitionSPtr const & get_RSP() const { return rsp_; }

        Common::ErrorCode GetPartition(
            /* [in][out] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_RESOLVED_SERVICE_PARTITION & resolvedServicePartition);

        Reliability::ServiceReplicaSet const& GetServiceReplicaSet();
        Common::ErrorCode CompareVersion(Api::IResolvedServicePartitionResultPtr other, /* [in][out] */ Common::Win32Long *result);
        Common::ErrorCode GetFMVersion(/* [in][out] */ std::int64_t *value);
        Common::ErrorCode GetGeneration(/* [in][out] */ std::int64_t *value);

    private:
        Naming::ResolvedServicePartitionSPtr rsp_;
    };
}
