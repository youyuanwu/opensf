// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <tuple>

namespace ServiceModel
{
    class ServiceHealth
        : public EntityHealthBase
    {
        DENY_COPY(ServiceHealth)
    public:
        ServiceHealth();

        ServiceHealth(
            std::wstring const & serviceName,
            std::vector<HealthEvent> && events,
            FABRIC_HEALTH_STATE aggregatedHealthState,
            std::vector<HealthEvaluation> && unhealthyEvaluations,
            std::vector<PartitionAggregatedHealthState> && partitionsAggregatedHealthStates,
            Management::HealthManager::HealthStatisticsUPtr && healthStatistics);

        ServiceHealth(ServiceHealth && other) = default;
        ServiceHealth & operator = (ServiceHealth && other) = default;

        virtual ~ServiceHealth();

        __declspec(property(get=get_ServiceName)) std::wstring const& ServiceName;
        std::wstring const& get_ServiceName() const { return serviceName_; }

        __declspec(property(get=get_PartitionsAggregatedHealthStates)) std::vector<PartitionAggregatedHealthState> const & PartitionsAggregatedHealthStates;
        std::vector<PartitionAggregatedHealthState> const & get_PartitionsAggregatedHealthStates() const { return partitionsAggregatedHealthStates_; }

        Common::ErrorCode ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_SERVICE_HEALTH & publicServiceHealth) const;

        Common::ErrorCode FromPublicApi(
            FABRIC_SERVICE_HEALTH const & publicServiceHealth);
        
        void WriteTo(/* [in] */ Common::TextWriter&, Common::FormatOptions const &) const override;
        void WriteToEtw(std::uint16_t contextSequenceId) const override;

        FABRIC_FIELDS_06(serviceName_, events_, aggregatedHealthState_, partitionsAggregatedHealthStates_, unhealthyEvaluations_, healthStats_);

        BEGIN_DYNAMIC_SIZE_ESTIMATION()
            DYNAMIC_SIZE_ESTIMATION_CHAIN()
            DYNAMIC_SIZE_ESTIMATION_MEMBER(serviceName_)
            DYNAMIC_SIZE_ESTIMATION_MEMBER(partitionsAggregatedHealthStates_)
        END_DYNAMIC_SIZE_ESTIMATION()

    private:
        std::wstring serviceName_;
        std::vector<PartitionAggregatedHealthState> partitionsAggregatedHealthStates_;

    public:
        static constexpr auto json_fields = std::tuple_cat(
            EntityHealthBase::json_fields,
            std::tuple{
                "Name", &ServiceHealth::serviceName_,
                "PartitionHealthStates", &ServiceHealth::partitionsAggregatedHealthStates_});
    };    
}
