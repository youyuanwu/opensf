// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

#include <cstdint>

namespace ServiceModel
{
    class ReplicaLoadInformationQueryResult
        : public Serialization::FabricSerializable
    {
    public:
        ReplicaLoadInformationQueryResult();

        ReplicaLoadInformationQueryResult(
            Common::Guid partitionId,
            std::int64_t replicaOrInstanceId,
            std::vector<ServiceModel::LoadMetricReport> && loadMetricReports);
                
        ReplicaLoadInformationQueryResult(ReplicaLoadInformationQueryResult const & other);
        ReplicaLoadInformationQueryResult(ReplicaLoadInformationQueryResult && other);

        ReplicaLoadInformationQueryResult const & operator = (ReplicaLoadInformationQueryResult const & other);
        ReplicaLoadInformationQueryResult const & operator = (ReplicaLoadInformationQueryResult && other);

        void ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_REPLICA_LOAD_INFORMATION & ) const ;

        Common::ErrorCode FromPublicApi(/* [in] */ FABRIC_REPLICA_LOAD_INFORMATION const& );
             
        void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const;
        std::wstring ToString() const;

        FABRIC_FIELDS_03(partitionId_, replicaOrInstanceId_, loadMetricReports_)

    private:
        Common::Guid partitionId_;
        std::int64_t replicaOrInstanceId_;
        std::vector<ServiceModel::LoadMetricReport> loadMetricReports_;

    public:
        static constexpr auto json_fields = std::tuple{
            "PartitionId", Common::JsonWireMember<&ReplicaLoadInformationQueryResult::partitionId_>{},
            "ReplicaOrInstanceId", Common::JsonWireMember<&ReplicaLoadInformationQueryResult::replicaOrInstanceId_>{},
            "ReportedLoad", &ReplicaLoadInformationQueryResult::loadMetricReports_};
    };
}
