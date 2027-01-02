// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <tuple>

namespace ServiceModel
{
    class PartitionedServiceDescWrapper
    {
        DENY_COPY(PartitionedServiceDescWrapper)
    public:
        PartitionedServiceDescWrapper();
        PartitionedServiceDescWrapper(
            FABRIC_SERVICE_KIND serviceKind,
            std::wstring const& applicationName,
            std::wstring const& serviceName,
            std::wstring const& serviceTypeName,
            Common::ByteBuffer const& initializationData,
            PartitionSchemeDescription::Enum partScheme,
            unsigned int partitionCount_,
            std::int64_t lowKeyInt64_,
            std::int64_t highKeyInt64_,
            std::vector<std::wstring> const& partitionNames,
            std::int32_t instanceCount,
            std::int32_t TargetReplicaSize,
            std::int32_t MinReplicaSize,
            bool HasPersistedState,
            std::wstring const& placementConstraints,
            std::vector<Reliability::ServiceCorrelationDescription> const& correlations,
            std::vector<Reliability::ServiceLoadMetricDescription> const& metrics,
            std::vector<ServicePlacementPolicyDescription> const& placementPolicies,
            FABRIC_STATEFUL_SERVICE_FAILOVER_SETTINGS_FLAGS flags,
            std::uint32_t ReplicaRestartWaitDurationSeconds,
            std::uint32_t QuorumLossWaitDurationSeconds,
            std::uint32_t StandByReplicaKeepDurationSeconds,
            FABRIC_MOVE_COST defaultMoveCost,
            ServicePackageActivationMode::Enum const servicePackageActivationMode,
            std::wstring const& serviceDnsName,
            std::vector<Reliability::ServiceScalingPolicyDescription> const & scalingPolicies);
       
        virtual ~PartitionedServiceDescWrapper() = default;

        PartitionedServiceDescWrapper & operator = (PartitionedServiceDescWrapper && other) = default;
        PartitionedServiceDescWrapper(PartitionedServiceDescWrapper && other) = default;

        Common::ErrorCode FromPublicApi(
            /* [in] */ FABRIC_SERVICE_DESCRIPTION const & serviceDescription);

        void ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_SERVICE_DESCRIPTION & serviceDescription) const;

        __declspec(property(get=get_ServiceKind)) FABRIC_SERVICE_KIND const &ServiceKind;
        __declspec(property(get=get_AppName, put=set_AppName)) std::wstring &ApplicationName;
        __declspec(property(get=get_ServiceName)) std::wstring const &ServiceName;
        __declspec(property(get=get_ServiceTypeName)) std::wstring const &ServiceTypeName;
        __declspec(property(get=get_InitData)) Common::ByteBuffer const &InitializationData;
        __declspec(property(get=get_PartitionScheme)) PartitionSchemeDescription::Enum const &PartitionScheme;
        __declspec(property(get=get_PartitionCount)) unsigned int const &PartitionCount;
        __declspec(property(get=get_LowKey)) std::int64_t const &LowKeyInt64;
        __declspec(property(get=get_HighKey)) std::int64_t const& HighKeyInt64;
        __declspec(property(get=get_PartitionNames)) std::vector<std::wstring> const& PartitionNames;
        __declspec(property(get=get_InstanceCount)) std::int32_t const& InstanceCount;
        __declspec(property(get=get_TargetReplicaSize)) std::int32_t const& TargetReplicaSetSize;
        __declspec(property(get=get_MinReplicaSize)) std::int32_t const& MinReplicaSetSize;
        __declspec(property(get=get_HasPersistedState)) bool const& HasPersistedState;
        __declspec(property(get=get_PlacementConstraints)) std::wstring const &PlacementConstraints;
        __declspec(property(get=get_Correlations)) std::vector<Reliability::ServiceCorrelationDescription> const &Correlations;
        __declspec(property(get=get_Metrics)) std::vector<Reliability::ServiceLoadMetricDescription> const &Metrics;
        __declspec(property(get=get_PlacementPolicies)) std::vector<ServicePlacementPolicyDescription> const &PlacementPolicies;
        __declspec(property(get=get_Flags)) FABRIC_STATEFUL_SERVICE_FAILOVER_SETTINGS_FLAGS Flags;
        __declspec(property(get=get_ReplicaRestartWaitDurationSeconds)) std::uint32_t ReplicaRestartWaitDurationSeconds;
        __declspec(property(get=get_QuorumLossWaitDurationSeconds)) std::uint32_t QuorumLossWaitDurationSeconds;
        __declspec(property(get=get_StandByReplicaKeepDurationSeconds)) std::uint32_t StandByReplicaKeepDurationSeconds;
        __declspec(property(get=get_IsServiceGroup, put=set_IsServiceGroup)) bool IsServiceGroup;
        __declspec(property(get=get_DefaultMoveCost)) FABRIC_MOVE_COST const DefaultMoveCost;
        __declspec(property(get=get_IsDefaultMoveCostSpecified)) bool const IsDefaultMoveCostSpecified;
        __declspec(property(get = get_PackageActivationMode)) ServicePackageActivationMode::Enum const PackageActivationMode;
        __declspec(property(get = get_ServiceDnsName)) std::wstring const &ServiceDnsName;
        __declspec(property(get = get_ScalingPolicies)) std::vector<Reliability::ServiceScalingPolicyDescription> const& ScalingPolicies;

        FABRIC_SERVICE_KIND const& get_ServiceKind() const { return serviceKind_; }
        std::wstring const& get_AppName() const { return applicationName_; }
        std::wstring const& get_ServiceName() const { return serviceName_; }
        std::wstring const& get_ServiceTypeName() const { return serviceTypeName_; }
        Common::ByteBuffer const& get_InitData() const { return initializationData_; }
        PartitionSchemeDescription::Enum const& get_PartitionScheme() const { return partitionDescription_.Scheme; }
        unsigned int const& get_PartitionCount() const { return partitionDescription_.PartitionCount; }
        std::int64_t const& get_LowKey() const { return partitionDescription_.LowKey; }
        std::int64_t const& get_HighKey() const { return partitionDescription_.HighKey; }
        std::vector<std::wstring> const& get_PartitionNames() const { return partitionDescription_.PartitionNames; }
        std::int32_t const& get_InstanceCount() const { return instanceCount_; }
        std::int32_t const& get_TargetReplicaSize() const { return targetReplicaSetSize_; }
        std::int32_t const& get_MinReplicaSize() const { return minReplicaSetSize_; }
        bool const& get_HasPersistedState() const { return hasPersistedState_; }
        std::wstring const & get_PlacementConstraints() const { return placementConstraints_; }
        FABRIC_STATEFUL_SERVICE_FAILOVER_SETTINGS_FLAGS get_Flags() const { return static_cast<FABRIC_STATEFUL_SERVICE_FAILOVER_SETTINGS_FLAGS>(flags_); }
        std::uint32_t get_ReplicaRestartWaitDurationSeconds() const { return replicaRestartWaitDurationSeconds_; }
        std::uint32_t get_QuorumLossWaitDurationSeconds() const { return quorumLossWaitDurationSeconds_; }
        std::uint32_t get_StandByReplicaKeepDurationSeconds() const { return standByReplicaKeepDurationSeconds_; }
        bool get_IsServiceGroup() const { return isServiceGroup_; }
        void set_IsServiceGroup (bool value) { isServiceGroup_ = value; }
        void set_AppName(std::wstring const& appName) { applicationName_ = appName; }
        FABRIC_MOVE_COST get_DefaultMoveCost() const { return defaultMoveCost_; }
        bool get_IsDefaultMoveCostSpecified() const { return isDefaultMoveCostSpecified_; }
        ServicePackageActivationMode::Enum get_PackageActivationMode() const { return servicePackageActivationMode_; }
        std::wstring const& get_ServiceDnsName() const { return serviceDnsName_; }
        std::vector<Reliability::ServiceScalingPolicyDescription> const& get_ScalingPolicies() const { return scalingPolicies_; }

        std::vector<Reliability::ServiceCorrelationDescription> const & get_Correlations() const
        {
            return correlations_;
        }

        std::vector<Reliability::ServiceLoadMetricDescription> const & get_Metrics() const
        {
            return metrics_;
        }

        std::vector<ServicePlacementPolicyDescription> const & get_PlacementPolicies() const
        {
            return placementPolicies_;
        }

    protected: // TODO: Are all these below need to be protected??

        Common::ErrorCode TraceAndGetErrorDetails(Common::ErrorCodeValue::Enum errorCode, std::wstring && msg);
        Common::ErrorCode TraceNullArgumentAndGetErrorDetails(std::wstring && msg);

        FABRIC_SERVICE_KIND serviceKind_;
        std::wstring applicationName_;
        std::wstring serviceName_;
        std::wstring serviceTypeName_;
        Common::ByteBuffer initializationData_;
        PartitionDescription partitionDescription_;     
        // stateless
        std::int32_t instanceCount_;
        // stateful
        std::int32_t targetReplicaSetSize_;
        std::int32_t minReplicaSetSize_;
        bool hasPersistedState_;

        std::int32_t flags_;
        std::uint32_t replicaRestartWaitDurationSeconds_{};
        std::uint32_t quorumLossWaitDurationSeconds_{};
        std::uint32_t standByReplicaKeepDurationSeconds_{};

        std::wstring placementConstraints_;
        std::vector<Reliability::ServiceCorrelationDescription> correlations_;
        std::vector<Reliability::ServiceLoadMetricDescription> metrics_;
        std::vector<ServicePlacementPolicyDescription> placementPolicies_;
        FABRIC_MOVE_COST defaultMoveCost_;
        bool isDefaultMoveCostSpecified_;
        bool isServiceGroup_;
        std::wstring serviceDnsName_;
        std::vector<Reliability::ServiceScalingPolicyDescription> scalingPolicies_;

    private:
        ServicePackageActivationMode::Enum servicePackageActivationMode_;

        Common::ErrorCode InitializePartitionDescription(
            ::FABRIC_PARTITION_SCHEME partitionScheme,
            void * partitionDescription, 
            ServiceModel::ServiceTypeIdentifier const & typeIdentifier);

        static constexpr auto isStateful = [](auto const & model) { return model.serviceKind_ == FABRIC_SERVICE_KIND_STATEFUL; };
        static constexpr auto isStateless = [](auto const & model) { return model.serviceKind_ == FABRIC_SERVICE_KIND_STATELESS; };

        template<auto Flag>
        static constexpr auto hasSetting = [](auto const & model) {
            return isStateful(model) && model.hasPersistedState_ && (model.flags_ & Flag) != 0;
        };

    public:
        static constexpr auto json_fields = std::tuple{
            "ServiceKind", Common::JsonWireMember<&PartitionedServiceDescWrapper::serviceKind_>{},
            "ApplicationName", &PartitionedServiceDescWrapper::applicationName_,
            "ServiceName", &PartitionedServiceDescWrapper::serviceName_,
            "ServiceTypeName", &PartitionedServiceDescWrapper::serviceTypeName_,
            "InitializationData", Common::JsonWireMember<&PartitionedServiceDescWrapper::initializationData_>{},
            "PartitionDescription", &PartitionedServiceDescWrapper::partitionDescription_,
            "TargetReplicaSetSize", Common::JsonConditionalMember<&PartitionedServiceDescWrapper::targetReplicaSetSize_, isStateful>{},
            "MinReplicaSetSize", Common::JsonConditionalMember<&PartitionedServiceDescWrapper::minReplicaSetSize_, isStateful>{},
            "HasPersistedState", Common::JsonConditionalMember<&PartitionedServiceDescWrapper::hasPersistedState_, isStateful>{},
            "InstanceCount", Common::JsonConditionalMember<&PartitionedServiceDescWrapper::instanceCount_, isStateless>{},
            "PlacementConstraints", &PartitionedServiceDescWrapper::placementConstraints_,
            "CorrelationScheme", &PartitionedServiceDescWrapper::correlations_,
            "ServiceLoadMetrics", &PartitionedServiceDescWrapper::metrics_,
            "ServicePlacementPolicies", &PartitionedServiceDescWrapper::placementPolicies_,
            "Flags", Common::JsonConditionalMember<&PartitionedServiceDescWrapper::flags_, isStateful>{},
            "ReplicaRestartWaitDurationSeconds", Common::JsonConditionalMember<&PartitionedServiceDescWrapper::replicaRestartWaitDurationSeconds_,
                hasSetting<FABRIC_STATEFUL_SERVICE_SETTINGS_REPLICA_RESTART_WAIT_DURATION>>{},
            "QuorumLossWaitDurationSeconds", Common::JsonConditionalMember<&PartitionedServiceDescWrapper::quorumLossWaitDurationSeconds_,
                hasSetting<FABRIC_STATEFUL_SERVICE_SETTINGS_QUORUM_LOSS_WAIT_DURATION>>{},
            "StandByReplicaKeepDurationSeconds", Common::JsonConditionalMember<&PartitionedServiceDescWrapper::standByReplicaKeepDurationSeconds_,
                hasSetting<FABRIC_STATEFUL_SERVICE_SETTINGS_STANDBY_REPLICA_KEEP_DURATION>>{},
            "DefaultMoveCost", Common::JsonWireMember<&PartitionedServiceDescWrapper::defaultMoveCost_>{},
            "IsDefaultMoveCostSpecified", &PartitionedServiceDescWrapper::isDefaultMoveCostSpecified_,
            "ServicePackageActivationMode", Common::JsonWireMember<&PartitionedServiceDescWrapper::servicePackageActivationMode_>{},
            "ServiceDnsName", &PartitionedServiceDescWrapper::serviceDnsName_,
            "ScalingPolicies", &PartitionedServiceDescWrapper::scalingPolicies_};
    };
}