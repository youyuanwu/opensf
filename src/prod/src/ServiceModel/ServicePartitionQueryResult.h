// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <tuple>

namespace ServiceModel
{
    class ServicePartitionQueryResult
        : public Serialization::FabricSerializable
        , public Common::ISizeEstimator
        , public IPageContinuationToken
    {
        DENY_COPY(ServicePartitionQueryResult)

    public:
        ServicePartitionQueryResult();

        ServicePartitionQueryResult(ServicePartitionQueryResult && other);

        static ServicePartitionQueryResult CreateStatelessServicePartitionQueryResult(
            ServicePartitionInformation const & partitionInformation,
            int instanceCount,
            FABRIC_QUERY_SERVICE_PARTITION_STATUS partitionStatus);

        static ServicePartitionQueryResult CreateStatefulServicePartitionQueryResult(
            ServicePartitionInformation const & partitionInformation,
            unsigned int targetReplicaSetSize,
            unsigned int minReplicaSetSize,
            FABRIC_QUERY_SERVICE_PARTITION_STATUS partitionStatus,
            std::int64_t lastQuorumLossDurationInSeconds,
            const Reliability::Epoch & CurrentConfigurationEpoch);

        __declspec(property(get=get_PartitionId)) Common::Guid const & PartitionId;
        Common::Guid const & get_PartitionId() const { return partitionInformation_.PartitionId; }

        __declspec(property(get=get_TargetReplicaSetSize)) unsigned int TargetReplicaSetSize;
        unsigned int get_TargetReplicaSetSize() const { return targetReplicaSetSize_; }

        __declspec(property(get=get_MinReplicaSetSize)) unsigned int MinReplicaSetSize;
        unsigned int get_MinReplicaSetSize() const { return minReplicaSetSize_; }

        __declspec(property(get=get_InQuorumLoss)) bool InQuorumLoss;
        bool get_InQuorumLoss() const { return partitionStatus_ == FABRIC_QUERY_SERVICE_PARTITION_STATUS_IN_QUORUM_LOSS; }

        __declspec(property(get=get_HealthState,put=put_HealthState)) FABRIC_HEALTH_STATE HealthState;
        FABRIC_HEALTH_STATE get_HealthState() const { return healthState_; }
        void put_HealthState(FABRIC_HEALTH_STATE healthState) { healthState_ = healthState; }

        __declspec(property(get = get_PartitionInformation)) ServicePartitionInformation const & PartitionInformation;
        ServicePartitionInformation const & get_PartitionInformation() const { return partitionInformation_; }

        void SetRenameAsPrimaryEpoch(bool renameAsPrimaryEpoch);

        ServicePartitionQueryResult const & operator = (ServicePartitionQueryResult && other);

        void ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_SERVICE_PARTITION_QUERY_RESULT_ITEM & publicServicePartitionQueryResult) const ;

        Common::ErrorCode FromPublicApi(/* [in] */ FABRIC_SERVICE_PARTITION_QUERY_RESULT_ITEM const& partitionQueryResult);

        // TODO: DYNAMIC_SIZE_ESTIMATION_MEMBER(currentConfigurationEpoch_) ?
        BEGIN_DYNAMIC_SIZE_ESTIMATION()
            DYNAMIC_ENUM_ESTIMATION_MEMBER(serviceResultKind_)
            DYNAMIC_SIZE_ESTIMATION_MEMBER(partitionInformation_)
            DYNAMIC_ENUM_ESTIMATION_MEMBER(healthState_)
            DYNAMIC_ENUM_ESTIMATION_MEMBER(partitionStatus_)
        END_DYNAMIC_SIZE_ESTIMATION()

        void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const;
        std::wstring ToString() const;

        FABRIC_FIELDS_09(serviceResultKind_, partitionInformation_, instanceCount_, targetReplicaSetSize_, minReplicaSetSize_, healthState_, partitionStatus_, lastQuorumLossDurationInSeconds_, currentConfigurationEpoch_)

        //
        // IPageContinuationToken methods
        //
        std::wstring CreateContinuationToken() const override;

    private:
        ServicePartitionQueryResult(
            ServicePartitionInformation const & partitionInformation,
            unsigned int targetReplicaSetSize,
            unsigned int minReplicaSetSize,
            FABRIC_QUERY_SERVICE_PARTITION_STATUS partitionStatus,
            std::int64_t lastQuorumLossDurationInSeconds,
            const Reliability::Epoch & currentConfigurationEpoch);

        ServicePartitionQueryResult(
            ServicePartitionInformation const & partitionInformation,
            int instanceCount,
            FABRIC_QUERY_SERVICE_PARTITION_STATUS partitionStatus);

        FABRIC_SERVICE_KIND serviceResultKind_;
        ServicePartitionInformation partitionInformation_;
        unsigned int targetReplicaSetSize_;
        unsigned int minReplicaSetSize_;
        int instanceCount_;
        FABRIC_HEALTH_STATE healthState_;
        FABRIC_QUERY_SERVICE_PARTITION_STATUS partitionStatus_;
        std::int64_t lastQuorumLossDurationInSeconds_;
        Reliability::Epoch currentConfigurationEpoch_;
        bool renameAsPrimaryEpoch_;

        static constexpr auto isStateless = [](auto const & model) { return model.serviceResultKind_ == FABRIC_SERVICE_KIND_STATELESS; };
        static constexpr auto isStateful = [](auto const & model) { return model.serviceResultKind_ == FABRIC_SERVICE_KIND_STATEFUL; };

    public:
        static constexpr auto json_fields = std::tuple{
            "ServiceKind", Common::JsonWireMember<&ServicePartitionQueryResult::serviceResultKind_>{},
            "PartitionInformation", &ServicePartitionQueryResult::partitionInformation_,
            "InstanceCount", Common::JsonConditionalMember<&ServicePartitionQueryResult::instanceCount_, isStateless>{},
            "TargetReplicaSetSize", Common::JsonConditionalMember<&ServicePartitionQueryResult::targetReplicaSetSize_, isStateful>{},
            "MinReplicaSetSize", Common::JsonConditionalMember<&ServicePartitionQueryResult::minReplicaSetSize_, isStateful>{},
            "HealthState", Common::JsonWireMember<&ServicePartitionQueryResult::healthState_>{},
            "PartitionStatus", Common::JsonWireMember<&ServicePartitionQueryResult::partitionStatus_>{},
            "LastQuorumLossDurationInSeconds", Common::JsonConditionalMember<&ServicePartitionQueryResult::lastQuorumLossDurationInSeconds_, isStateful>{},
            "CurrentConfigurationEpoch", Common::JsonConditionalMember<&ServicePartitionQueryResult::currentConfigurationEpoch_, isStateful,
                [](auto const & model) { return !model.renameAsPrimaryEpoch_; }>{},
            "PrimaryEpoch", Common::JsonConditionalMember<&ServicePartitionQueryResult::currentConfigurationEpoch_, isStateful,
                [](auto const & model) { return model.renameAsPrimaryEpoch_; }>{}};
    };

    // Used to serialize results in REST
    QUERY_JSON_LIST(PartitionList, ServicePartitionQueryResult)
}
