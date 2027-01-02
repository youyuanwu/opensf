// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

#include <tuple>

namespace ServiceModel
{
    class PrimaryReplicatorStatusQueryResult
        : public ReplicatorStatusQueryResult
    {
    private:
        PrimaryReplicatorStatusQueryResult(
            std::shared_ptr<ReplicatorQueueStatus> && replicationQueueStatus,
            std::vector<RemoteReplicatorStatus> && remoteReplicators);

    public:
        static ReplicatorStatusQueryResultSPtr Create(
            std::shared_ptr<ReplicatorQueueStatus> && replicationQueueStatus,
            std::vector<RemoteReplicatorStatus> && remoteReplicators);

        PrimaryReplicatorStatusQueryResult(PrimaryReplicatorStatusQueryResult && other);
        
        PrimaryReplicatorStatusQueryResult();

        PrimaryReplicatorStatusQueryResult & operator=(PrimaryReplicatorStatusQueryResult && other);

        Common::ErrorCode ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_REPLICATOR_STATUS_QUERY_RESULT & publicResult) const ;

        Common::ErrorCode FromPublicApi(
            /* [in] */ FABRIC_REPLICATOR_STATUS_QUERY_RESULT const & publicResult) ;

        void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const;
        std::wstring ToString() const;

        FABRIC_FIELDS_03(
            role_,
            replicationQueueStatus_,
            remoteReplicators_);

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Reflect(*this, json_fields);
        }

    private:
        ReplicatorQueueStatusSPtr replicationQueueStatus_;
        std::vector<RemoteReplicatorStatus> remoteReplicators_;

    public:
        static constexpr auto json_fields = std::tuple_cat(json_base_fields, std::tuple{
            "ReplicationQueueStatus", Common::JsonConditionalMember<&PrimaryReplicatorStatusQueryResult::replicationQueueStatus_,
                [](auto const & model) { return model.replicationQueueStatus_ != nullptr; }>{},
            "RemoteReplicators", &PrimaryReplicatorStatusQueryResult::remoteReplicators_});
    };
}
