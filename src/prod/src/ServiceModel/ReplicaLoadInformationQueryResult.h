// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

#include <cstdint>

namespace ServiceModel
{
    class ReplicaLoadInformationQueryResult
        : public Serialization::FabricSerializable
        , public Common::IFabricJsonSerializable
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
             
        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(Constants::PartitionId, partitionId_);
            fields.Field(Constants::ReplicaOrInstanceId, replicaOrInstanceId_);
            fields.Field(Constants::ReportedLoad, loadMetricReports_);
        }

        void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const;
        std::wstring ToString() const;

        FABRIC_FIELDS_03(partitionId_, replicaOrInstanceId_, loadMetricReports_)

    private:
        Common::Guid partitionId_;
        std::int64_t replicaOrInstanceId_;
        std::vector<ServiceModel::LoadMetricReport> loadMetricReports_;
    };
}
