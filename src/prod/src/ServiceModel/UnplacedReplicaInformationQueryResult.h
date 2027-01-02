// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace ServiceModel
{
    class UnplacedReplicaInformationQueryResult
        : public Serialization::FabricSerializable
    {
    public:
        UnplacedReplicaInformationQueryResult();

        UnplacedReplicaInformationQueryResult(std::wstring serviceName, Common::Guid partitionId, std::vector<std::wstring> && unplacedReplicaDetails);

        UnplacedReplicaInformationQueryResult(UnplacedReplicaInformationQueryResult const & other);
        UnplacedReplicaInformationQueryResult(UnplacedReplicaInformationQueryResult && other);

        UnplacedReplicaInformationQueryResult const & operator = (UnplacedReplicaInformationQueryResult const & other);
        UnplacedReplicaInformationQueryResult const & operator = (UnplacedReplicaInformationQueryResult && other);

        __declspec(property(get=get_UnplacedReplicaDetails)) std::vector<std::wstring> & UnplacedReplicaDetails;
        std::vector<std::wstring> & get_UnplacedReplicaDetails() { return unplacedReplicaDetails_; }

        void ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_UNPLACED_REPLICA_INFORMATION & ) const ;

        Common::ErrorCode FromPublicApi(/* [in] */ FABRIC_UNPLACED_REPLICA_INFORMATION const& );

        void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const;
        std::wstring ToString() const;

        FABRIC_FIELDS_03(serviceName_, partitionId_, unplacedReplicaDetails_)

    private:
        std::wstring serviceName_;
        Common::Guid partitionId_;
        std::vector<std::wstring> unplacedReplicaDetails_;


    public:
        static constexpr auto json_fields = std::tuple{
            "ServiceName", &UnplacedReplicaInformationQueryResult::serviceName_,
            "PartitionId", Common::JsonWireMember<&UnplacedReplicaInformationQueryResult::partitionId_>{},
            "UnplacedReplicaDetails", &UnplacedReplicaInformationQueryResult::unplacedReplicaDetails_};
    };
}
