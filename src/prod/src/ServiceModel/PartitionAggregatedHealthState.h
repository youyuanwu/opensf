// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace ServiceModel
{
    class PartitionAggregatedHealthState
        : public Serialization::FabricSerializable
        , public Common::ISizeEstimator
        , public IPageContinuationToken
    {
    public:
        PartitionAggregatedHealthState();

        PartitionAggregatedHealthState(
            Common::Guid const & partitionId,
            FABRIC_HEALTH_STATE aggregatedHealthState);

        PartitionAggregatedHealthState(PartitionAggregatedHealthState const & other) = default;
        PartitionAggregatedHealthState & operator = (PartitionAggregatedHealthState const & other) = default;

        PartitionAggregatedHealthState(PartitionAggregatedHealthState && other) = default;
        PartitionAggregatedHealthState & operator = (PartitionAggregatedHealthState && other) = default;

        ~PartitionAggregatedHealthState();

        __declspec(property(get=get_PartitionId)) Common::Guid const& PartitionId;
        Common::Guid const& get_PartitionId() const { return partitionId_; }
    
        __declspec(property(get=get_AggregatedHealthState)) FABRIC_HEALTH_STATE AggregatedHealthState;
        FABRIC_HEALTH_STATE get_AggregatedHealthState() const { return aggregatedHealthState_; }

        Common::ErrorCode ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_PARTITION_HEALTH_STATE & publicPartitionAggregatedHealthState) const;

        Common::ErrorCode FromPublicApi(
            FABRIC_PARTITION_HEALTH_STATE const & publicPartitionAggregatedHealthState);
        
        void WriteTo(/* [in] */ Common::TextWriter&, Common::FormatOptions const &) const;
        std::wstring ToString() const;

        //
        // IPageContinuationToken methods
        //
        std::wstring CreateContinuationToken() const override;

        FABRIC_FIELDS_02(partitionId_, aggregatedHealthState_);

        BEGIN_DYNAMIC_SIZE_ESTIMATION()
            DYNAMIC_SIZE_ESTIMATION_MEMBER(partitionId_)
            DYNAMIC_ENUM_ESTIMATION_MEMBER(aggregatedHealthState_)
        END_DYNAMIC_SIZE_ESTIMATION()

    private:
        Common::Guid partitionId_;
        FABRIC_HEALTH_STATE aggregatedHealthState_;

    public:
        static constexpr auto json_fields = std::tuple{
            "PartitionId", Common::JsonWireMember<&PartitionAggregatedHealthState::partitionId_>{},
            "AggregatedHealthState", Common::JsonWireMember<&PartitionAggregatedHealthState::aggregatedHealthState_>{}};
    };    
}
