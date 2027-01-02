// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace ServiceModel
{
    class PartitionHealthStateFilter
        : public Serialization::FabricSerializable
    {
        DENY_COPY(PartitionHealthStateFilter)

    public:
        PartitionHealthStateFilter();

        explicit PartitionHealthStateFilter(
            HealthStateFilterMask healthStateFilter);

        PartitionHealthStateFilter(PartitionHealthStateFilter && other) = default;
        PartitionHealthStateFilter & operator = (PartitionHealthStateFilter && other) = default;

        virtual ~PartitionHealthStateFilter();

        __declspec(property(get=get_HealthStateFilter)) HealthStateFilterMask HealthStateFilter;
        HealthStateFilterMask get_HealthStateFilter() const { return healthStateFilter_; }

        __declspec(property(get=get_PartitionIdFilter, put=set_PartitionIdFilter)) Common::Guid PartitionIdFilter;
        Common::Guid get_PartitionIdFilter() const { return partitionIdFilter_; }
        void set_PartitionIdFilter(Common::Guid value) { partitionIdFilter_ = value; }

        __declspec(property(get=get_ReplicaFilters)) ReplicaHealthStateFilterList const & ReplicaFilters;
        ReplicaHealthStateFilterList const & get_ReplicaFilters() const { return replicaFilters_; }

        void AddReplicaHealthStateFilter(ReplicaHealthStateFilter && replica) { replicaFilters_.push_back(std::move(replica)); }
        
        std::wstring ToJsonString() const;
        static Common::ErrorCode FromJsonString(std::wstring const & str, /* [in][out] */ PartitionHealthStateFilter & filter);

        bool IsRespected(FABRIC_HEALTH_STATE healthState) const;

        Common::ErrorCode FromPublicApi(FABRIC_PARTITION_HEALTH_STATE_FILTER const & publicPartitionHealthStateFilter);

        Common::ErrorCode ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_PARTITION_HEALTH_STATE_FILTER & publicFilter) const;

        FABRIC_FIELDS_03(healthStateFilter_, partitionIdFilter_, replicaFilters_);

    private:
        HealthStateFilterMask healthStateFilter_;
        Common::Guid partitionIdFilter_;
        ReplicaHealthStateFilterList replicaFilters_;

    public:
        static constexpr auto json_fields = std::tuple{
            "HealthStateFilter", Common::JsonWireMember<&PartitionHealthStateFilter::healthStateFilter_>{},
            "PartitionIdFilter", Common::JsonWireMember<&PartitionHealthStateFilter::partitionIdFilter_>{},
            "ReplicaFilters", &PartitionHealthStateFilter::replicaFilters_};
    };

    using PartitionHealthStateFilterList = std::vector<PartitionHealthStateFilter>;
    using PartitionHealthStateFilterListWrapper = HealthStateFilterList<PartitionHealthStateFilter, FABRIC_PARTITION_HEALTH_STATE_FILTER, FABRIC_PARTITION_HEALTH_STATE_FILTER_LIST>;
}

DEFINE_USER_ARRAY_UTILITY(ServiceModel::PartitionHealthStateFilter)
