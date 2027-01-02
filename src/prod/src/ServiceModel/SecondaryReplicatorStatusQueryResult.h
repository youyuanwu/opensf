// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

#include <tuple>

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
            fields.Reflect(*this, json_fields);
        }

    private:
        ReplicatorQueueStatusSPtr replicationQueueStatus_;
        Common::DateTime lastReplicationOperationReceivedTime_;
        
        bool isInBuild_;
        ReplicatorQueueStatusSPtr copyQueueStatus_;
        Common::DateTime lastCopyOperationReceivedTime_;

        Common::DateTime lastAcknowledgementSentTime_;

    public:
        static constexpr auto json_fields = std::tuple_cat(json_base_fields, std::tuple{
            "ReplicationQueueStatus", Common::JsonConditionalMember<&SecondaryReplicatorStatusQueryResult::replicationQueueStatus_,
                [](auto const & model) { return model.replicationQueueStatus_ != nullptr; }>{},
            "LastReplicationOperationReceivedTimeUtc", Common::JsonWireMember<&SecondaryReplicatorStatusQueryResult::lastReplicationOperationReceivedTime_>{},
            "IsInBuild", &SecondaryReplicatorStatusQueryResult::isInBuild_,
            "CopyQueueStatus", Common::JsonConditionalMember<&SecondaryReplicatorStatusQueryResult::copyQueueStatus_,
                [](auto const & model) { return model.copyQueueStatus_ != nullptr; }>{},
            "LastCopyOperationReceivedTimeUtc", Common::JsonWireMember<&SecondaryReplicatorStatusQueryResult::lastCopyOperationReceivedTime_>{},
            "LastAcknowledgementSentTimeUtc", Common::JsonWireMember<&SecondaryReplicatorStatusQueryResult::lastAcknowledgementSentTime_>{}});
    };
}
