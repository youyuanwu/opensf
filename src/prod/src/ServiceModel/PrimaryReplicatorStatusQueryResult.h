// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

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
            __super::JsonProperties(fields);
            fields.Field(Constants::ReplicationQueueStatus, replicationQueueStatus_);
            fields.Field(Constants::RemoteReplicators, remoteReplicators_);
        }

    private:
        ReplicatorQueueStatusSPtr replicationQueueStatus_;
        std::vector<RemoteReplicatorStatus> remoteReplicators_;
    };
}
