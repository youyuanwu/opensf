// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <tuple>

namespace ServiceModel
{
    class RemoteReplicatorAcknowledgementDetail
        : public Serialization::FabricSerializable
    {
    public:
        RemoteReplicatorAcknowledgementDetail();

        RemoteReplicatorAcknowledgementDetail(
            std::int64_t avgReplicationReceiveAckDuration,
            std::int64_t avgReplicationApplyAckDuration,
            FABRIC_SEQUENCE_NUMBER notReceivedReplicationCount,
            FABRIC_SEQUENCE_NUMBER receivedAndNotAppliedReplicationCount);

        RemoteReplicatorAcknowledgementDetail(RemoteReplicatorAcknowledgementDetail && other);
                RemoteReplicatorAcknowledgementDetail & operator=(RemoteReplicatorAcknowledgementDetail && other);

        Common::ErrorCode ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_REMOTE_REPLICATOR_ACKNOWLEDGEMENT_DETAIL & publicResult) const ;

        Common::ErrorCode FromPublicApi(
            /* [in] */ FABRIC_REMOTE_REPLICATOR_ACKNOWLEDGEMENT_DETAIL & publicResult) ;

        void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const;
        std::wstring ToString() const;

        FABRIC_FIELDS_04(
            avgReceiveAckDuration_,
            avgApplyAckDuration_,
            notReceivedCount_,
            receivedAndNotAppliedCount_);

    private:
        std::int64_t avgReceiveAckDuration_;
        std::int64_t avgApplyAckDuration_;
        FABRIC_SEQUENCE_NUMBER notReceivedCount_;
        FABRIC_SEQUENCE_NUMBER receivedAndNotAppliedCount_;

    public:
        static constexpr auto json_fields = std::tuple{
            "AverageReceiveDuration", Common::JsonWireMember<&RemoteReplicatorAcknowledgementDetail::avgReceiveAckDuration_>{},
            "AverageApplyDuration", Common::JsonWireMember<&RemoteReplicatorAcknowledgementDetail::avgApplyAckDuration_>{},
            "NotReceivedCount", Common::JsonWireMember<&RemoteReplicatorAcknowledgementDetail::notReceivedCount_>{},
            "ReceivedAndNotAppliedCount", Common::JsonWireMember<&RemoteReplicatorAcknowledgementDetail::receivedAndNotAppliedCount_>{}};
    };
}

DEFINE_USER_ARRAY_UTILITY(ServiceModel::RemoteReplicatorAcknowledgementDetail);
