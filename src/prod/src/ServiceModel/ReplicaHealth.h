// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace ServiceModel
{
    class ReplicaHealth
        : public EntityHealthBase
    {
    public:
        ReplicaHealth();

        ReplicaHealth(
            FABRIC_SERVICE_KIND kind,
            Common::Guid const & partitionId,
            FABRIC_REPLICA_ID replicaId,
            std::vector<HealthEvent> && events,
            FABRIC_HEALTH_STATE aggregatedHealthState,
            std::vector<HealthEvaluation> && unhealthyEvaluations);

        ReplicaHealth(ReplicaHealth && other) = default;
        ReplicaHealth & operator = (ReplicaHealth && other) = default;

        virtual ~ReplicaHealth();

        __declspec(property(get=get_Kind)) FABRIC_SERVICE_KIND  Kind;
        FABRIC_SERVICE_KIND get_Kind() const { return kind_; }

        __declspec(property(get=get_PartitionId)) Common::Guid const& PartitionId;
        Common::Guid const& get_PartitionId() const { return partitionId_; }

        __declspec(property(get=get_ReplicaId)) FABRIC_REPLICA_ID ReplicaId;
        FABRIC_REPLICA_ID get_ReplicaId() const { return replicaId_; }

        Common::ErrorCode ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_REPLICA_HEALTH & publicReplicaHealth) const;

        Common::ErrorCode FromPublicApi(
            FABRIC_REPLICA_HEALTH const & publicReplicaHealth);

        FABRIC_FIELDS_06(kind_, partitionId_, replicaId_, events_, aggregatedHealthState_, unhealthyEvaluations_);

        BEGIN_DYNAMIC_SIZE_ESTIMATION()
            DYNAMIC_SIZE_ESTIMATION_CHAIN()
            DYNAMIC_ENUM_ESTIMATION_MEMBER(kind_)
            DYNAMIC_SIZE_ESTIMATION_MEMBER(partitionId_)
        END_DYNAMIC_SIZE_ESTIMATION()

    private:
        FABRIC_SERVICE_KIND kind_;
        Common::Guid partitionId_;
        FABRIC_REPLICA_ID replicaId_;

    public:
        static constexpr auto json_fields = std::tuple{
            "ServiceKind", Common::JsonWireMember<&ReplicaHealth::kind_>{},
            "PartitionId", Common::JsonWireMember<&ReplicaHealth::partitionId_>{},
            "ReplicaId", Common::JsonConditionalMember<&ReplicaHealth::replicaId_,
                [](auto const & model) { return model.kind_ == FABRIC_SERVICE_KIND_STATEFUL; }>{},
            "InstanceId", Common::JsonConditionalMember<&ReplicaHealth::replicaId_,
                [](auto const & model) { return model.kind_ == FABRIC_SERVICE_KIND_STATELESS; }>{},
            "HealthEvents", &ReplicaHealth::events_,
            "AggregatedHealthState", Common::JsonWireMember<&ReplicaHealth::aggregatedHealthState_>{},
            "UnhealthyEvaluations", &ReplicaHealth::unhealthyEvaluations_};

        auto json_input()
        {
            return Common::JsonAliasInput<ReplicaHealth, &ReplicaHealth::replicaId_, "InstanceId">{*this, {}};
        }
    };    
}
