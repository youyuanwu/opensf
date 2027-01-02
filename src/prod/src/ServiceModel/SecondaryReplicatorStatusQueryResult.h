// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

namespace ServiceModel
{
    class SecondaryReplicatorStatusQueryResult
        : public ReplicatorStatusQueryResult
    {
    private:
        SecondaryReplicatorStatusQueryResult(
            ReplicatorQueueStatusSPtr && replicationQueueStatus,
            Common::DateTime && lastReplicationOperationReceivedTime,
            bool isInBuild,
            ReplicatorQueueStatusSPtr && copyQueueStatus,
            Common::DateTime && lastCopyOperationReceivedTime,
            Common::DateTime && lastAcknowledgementSentTime);

    public:
        SecondaryReplicatorStatusQueryResult();

        SecondaryReplicatorStatusQueryResult(SecondaryReplicatorStatusQueryResult && other);

        static ReplicatorStatusQueryResultSPtr Create(
            ReplicatorQueueStatusSPtr && replicationQueueStatus,
            Common::DateTime && lastReplicationOperationReceivedTime,
            bool isInBuild,
            ReplicatorQueueStatusSPtr && copyQueueStatus,
            Common::DateTime && lastCopyOperationReceivedTime,
            Common::DateTime && lastAcknowledgementSentTime);
         
        SecondaryReplicatorStatusQueryResult const & operator = (SecondaryReplicatorStatusQueryResult && other);

        Common::ErrorCode ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_REPLICATOR_STATUS_QUERY_RESULT & publicResult) const ;

        Common::ErrorCode FromPublicApi(
            /* [in] */ FABRIC_REPLICATOR_STATUS_QUERY_RESULT const & publicResult) ;

        void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const;
        std::wstring ToString() const;

        FABRIC_FIELDS_07(
            role_,
            replicationQueueStatus_,
            lastReplicationOperationReceivedTime_,
            isInBuild_, 
            copyQueueStatus_, 
            lastCopyOperationReceivedTime_, 
            lastAcknowledgementSentTime_);

        void JsonProperties(Common::JsonFields & fields) override
        {
            __super::JsonProperties(fields);
            fields.Field(Constants::ReplicationQueueStatus, replicationQueueStatus_);
            fields.Field(Constants::LastReplicationOperationReceivedTimeUtc, lastReplicationOperationReceivedTime_);
            fields.Field(Constants::IsInBuild, isInBuild_);
            fields.Field(Constants::CopyQueueStatus, copyQueueStatus_);
            fields.Field(Constants::LastCopyOperationReceivedTimeUtc, lastCopyOperationReceivedTime_);
            fields.Field(Constants::LastAcknowledgementSentTimeUtc, lastAcknowledgementSentTime_);
        }

    private:
        ReplicatorQueueStatusSPtr replicationQueueStatus_;
        Common::DateTime lastReplicationOperationReceivedTime_;
        
        bool isInBuild_;
        ReplicatorQueueStatusSPtr copyQueueStatus_;
        Common::DateTime lastCopyOperationReceivedTime_;

        Common::DateTime lastAcknowledgementSentTime_;
    };
}
