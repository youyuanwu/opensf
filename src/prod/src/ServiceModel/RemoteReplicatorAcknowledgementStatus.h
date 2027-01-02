// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace ServiceModel
{
    class RemoteReplicatorAcknowledgementStatus
        : public Serialization::FabricSerializable
    {
    public:
        RemoteReplicatorAcknowledgementStatus();

        RemoteReplicatorAcknowledgementStatus(
            RemoteReplicatorAcknowledgementDetail && replicationStreamAcknowledgementDetail,
            RemoteReplicatorAcknowledgementDetail && copyStreamAcknowledgementDetail);

        RemoteReplicatorAcknowledgementStatus(RemoteReplicatorAcknowledgementStatus && other);
        
        RemoteReplicatorAcknowledgementStatus & operator=(RemoteReplicatorAcknowledgementStatus && other);

        Common::ErrorCode ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_REMOTE_REPLICATOR_ACKNOWLEDGEMENT_STATUS & publicResult) const ;

        Common::ErrorCode FromPublicApi(
            /* [in] */ FABRIC_REMOTE_REPLICATOR_ACKNOWLEDGEMENT_STATUS & publicResult) ;

        void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const ;
        std::wstring ToString() const;

        FABRIC_FIELDS_02(
            replicationStreamAcknowledgementDetail_,
            copyStreamAcknowledgementDetail_);

    private:
        RemoteReplicatorAcknowledgementDetail replicationStreamAcknowledgementDetail_;
        RemoteReplicatorAcknowledgementDetail copyStreamAcknowledgementDetail_;

    public:
        static constexpr auto json_fields = std::tuple{
            "ReplicationStreamAcknowledgementDetail", &RemoteReplicatorAcknowledgementStatus::replicationStreamAcknowledgementDetail_,
            "CopyStreamAcknowledgementDetail", &RemoteReplicatorAcknowledgementStatus::copyStreamAcknowledgementDetail_};
    };
}

DEFINE_USER_ARRAY_UTILITY(ServiceModel::RemoteReplicatorAcknowledgementStatus);
