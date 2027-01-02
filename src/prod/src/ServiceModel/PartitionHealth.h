// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <tuple>

namespace ServiceModel
{
    class PartitionHealth
        : public EntityHealthBase
    {
        DENY_COPY(PartitionHealth)
    public:
        PartitionHealth();

        PartitionHealth(
            Common::Guid const & partitionId,
            std::vector<HealthEvent> && events,
            FABRIC_HEALTH_STATE aggregatedHealthState,
            std::vector<HealthEvaluation> && unhealthyEvaluations,
            std::vector<ReplicaAggregatedHealthState> && replicasAggregatedHealthStates,
            Management::HealthManager::HealthStatisticsUPtr && healthStatistics);
        
        PartitionHealth(PartitionHealth && other) = default;
        PartitionHealth & operator= (PartitionHealth && other) = default;

        virtual ~PartitionHealth();

        __declspec(property(get=get_PartitionId)) Common::Guid const& PartitionId;
        Common::Guid const& get_PartitionId() const { return partitionId_; }

        __declspec(property(get=get_ReplicasAggregatedHealthStates)) std::vector<ReplicaAggregatedHealthState> const & ReplicasAggregatedHealthStates;
        std::vector<ReplicaAggregatedHealthState> const & get_ReplicasAggregatedHealthStates() const { return replicasAggregatedHealthStates_; }

        Common::ErrorCode ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_PARTITION_HEALTH & publicPartitionHealth) const;

        Common::ErrorCode FromPublicApi(
            FABRIC_PARTITION_HEALTH const & publicPartitionHealth);
        
        void WriteTo(/* [in] */ Common::TextWriter&, Common::FormatOptions const &) const override;
        void WriteToEtw(std::uint16_t contextSequenceId) const override;
        
        FABRIC_FIELDS_06(partitionId_, events_, aggregatedHealthState_, replicasAggregatedHealthStates_, unhealthyEvaluations_, healthStats_);

        BEGIN_DYNAMIC_SIZE_ESTIMATION()
            DYNAMIC_SIZE_ESTIMATION_CHAIN()
            DYNAMIC_SIZE_ESTIMATION_MEMBER(replicasAggregatedHealthStates_)
        END_DYNAMIC_SIZE_ESTIMATION()

    private:
        Common::Guid partitionId_;
        std::vector<ReplicaAggregatedHealthState> replicasAggregatedHealthStates_;

    public:
        static constexpr auto json_fields = std::tuple_cat(
            EntityHealthBase::json_fields,
            std::tuple{
                "PartitionId", Common::JsonWireMember<&PartitionHealth::partitionId_>{},
                "ReplicaHealthStates", &PartitionHealth::replicasAggregatedHealthStates_});
    };    
}
