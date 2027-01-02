// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

#include <cstdint>

namespace ServiceModel
{
    class RemoteReplicatorAcknowledgementDetail
        : public Serialization::FabricSerializable
        , public Common::IFabricJsonSerializable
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

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(Constants::AverageReceiveDuration, avgReceiveAckDuration_);
            fields.Field(Constants::AverageApplyDuration, avgApplyAckDuration_);
            fields.Field(Constants::NotReceivedCount, notReceivedCount_);
            fields.Field(Constants::ReceivedAndNotAppliedCount, receivedAndNotAppliedCount_);
        }

    private:
        std::int64_t avgReceiveAckDuration_;
        std::int64_t avgApplyAckDuration_;
        FABRIC_SEQUENCE_NUMBER notReceivedCount_;
        FABRIC_SEQUENCE_NUMBER receivedAndNotAppliedCount_;
    };
}

DEFINE_USER_ARRAY_UTILITY(ServiceModel::RemoteReplicatorAcknowledgementDetail);
