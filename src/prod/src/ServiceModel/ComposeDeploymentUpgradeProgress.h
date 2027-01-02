// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <tuple>

namespace ServiceModel
{
    class ComposeDeploymentUpgradeProgress
        : public Serialization::FabricSerializable
    {
        public:
            ComposeDeploymentUpgradeProgress();

            ComposeDeploymentUpgradeProgress(
                std::wstring deploymentName,
                Common::NamingUri && applicationName,
                RollingUpgradeMode::Enum rollingUpgradeMode,
                std::uint32_t replicaSetCheckTimeoutInSeconds,
                RollingUpgradeMonitoringPolicy const & monitoringPolicy,
                std::shared_ptr<ApplicationHealthPolicy> healthPolicy,
                std::wstring const & targetAppTypeVersion,
                ComposeDeploymentUpgradeState::Enum upgradeState,
                std::wstring && statusDetails);
        
            ComposeDeploymentUpgradeProgress(
                std::wstring const & deploymentName,
                Common::NamingUri && applicationName,
                UpgradeType::Enum const upgradeType,
                RollingUpgradeMode::Enum const rollingUpgradeMode,
                std::uint32_t const replicaSetCheckTimeoutInSeconds,
                RollingUpgradeMonitoringPolicy const & monitoringPolicy,
                std::shared_ptr<ApplicationHealthPolicy> healthPolicy,
                std::wstring const & targetAppTypeVersion,
                ComposeDeploymentUpgradeState::Enum const upgradeState,
                std::wstring && inProgressUpgradeDomain,
                std::vector<std::wstring> completedUpgradeDomains,
                std::vector<std::wstring> pendingUpgradeDomains,
                std::uint64_t upgradeInstance,
                Common::TimeSpan upgradeDuration,
                Common::TimeSpan currentUpgradeDomainDuration,
                std::vector<HealthEvaluation> && unhealthyEvaluations,
                Reliability::UpgradeDomainProgress && currentUpgradeDomainProgress,
                std::wstring && statusDetails,
                Management::ClusterManager::CommonUpgradeContextData && commonUpgradeContextData);

            __declspec(property(get=get_DeploymentName)) std::wstring const & DeploymentName;
            std::wstring const & get_DeploymentName() const { return deploymentName_; }

            __declspec(property(get=get_ApplicationName)) Common::NamingUri const & ApplicationName;
            Common::NamingUri const & get_ApplicationName() const { return applicationName_; }

            __declspec(property(get=get_UpgradeKind)) UpgradeType::Enum UpgradeKind;
            UpgradeType::Enum get_UpgradeKind() const { return upgradeType_; }

            __declspec(property(get=get_RollingUpgradeMode)) RollingUpgradeMode::Enum RollingUpgradeMode;
            RollingUpgradeMode::Enum get_RollingUpgradeMode() const { return rollingUpgradeMode_; }

            __declspec(property(get=get_ForceRestart)) bool ForceRestart;
            bool get_ForceRestart() const { return forceRestart_; }

            __declspec(property(get=get_ReplicaSetCheckTimeoutInSeconds)) std::uint32_t ReplicaSetCheckTimeoutInSeconds;
            std::uint32_t get_ReplicaSetCheckTimeoutInSeconds() const { return replicaSetCheckTimeoutInSeconds_; }

            __declspec(property(get=get_HealthPolicy)) std::shared_ptr<ApplicationHealthPolicy> HealthPolicy;
            std::shared_ptr<ApplicationHealthPolicy> get_HealthPolicy() const { return healthPolicy_; }

            __declspec(property(get=get_TargetApplicationTypeVersion)) std::wstring const & TargetApplicationTypeVersion;
            std::wstring const & get_TargetApplicationTypeVersion() const { return targetAppTypeVersion_; }

            __declspec(property(get=get_ComposeDeploymentUpgradeState)) ComposeDeploymentUpgradeState::Enum const UpgradeState;
            ComposeDeploymentUpgradeState::Enum const get_ComposeDeploymentUpgradeState() const { return composeDeploymentUpgradeState_; }

            __declspec(property(get=get_InProgressUpgradeDomain)) std::wstring const & InProgressUpgradeDomain;
            std::wstring const & get_InProgressUpgradeDomain() const { return inProgressUpgradeDomain_; }

            __declspec(property(get=get_NextUpgradeDomain)) std::wstring const & NextUpgradeDomain;
            std::wstring const & get_NextUpgradeDomain() const { return nextUpgradeDomain_; }

            __declspec(property(get=get_CompletedUpgradeDomains)) std::vector<std::wstring> const & CompletedUpgradeDomains;
            std::vector<std::wstring> const & get_CompletedUpgradeDomains() const { return completedUpgradeDomains_; }

            __declspec(property(get=get_PendingUpgradeDomains)) std::vector<std::wstring> const & PendingUpgradeDomains;
            std::vector<std::wstring> const & get_PendingUpgradeDomains() const { return pendingUpgradeDomains_; }

            __declspec(property(get=get_UpgradeDuration)) Common::TimeSpan const & UpgradeDuration;
            Common::TimeSpan const & get_UpgradeDuration() const { return upgradeDuration_; }

            __declspec(property(get=get_CurrentUpgradeDomainDuration)) Common::TimeSpan const & CurrentUpgradeDomainDuration;
            Common::TimeSpan const & get_CurrentUpgradeDomainDuration() const { return currentUpgradeDomainDuration_; }

            FABRIC_COMPOSE_DEPLOYMENT_UPGRADE_STATE ToPublicUpgradeState() const;

            void ToPublicApi(/* [in] */ Common::ScopedHeap &, /* [out] */ FABRIC_COMPOSE_DEPLOYMENT_UPGRADE_PROGRESS &) const;

            FABRIC_FIELDS_21(
                deploymentName_,
                applicationName_,
                upgradeType_,
                rollingUpgradeMode_,
                forceRestart_,
                replicaSetCheckTimeoutInSeconds_,
                monitoringPolicy_,
                healthPolicy_,
                targetAppTypeVersion_,
                composeDeploymentUpgradeState_,
                inProgressUpgradeDomain_,
                nextUpgradeDomain_,
                completedUpgradeDomains_,
                pendingUpgradeDomains_,
                upgradeDuration_,
                currentUpgradeDomainDuration_,
                unhealthyEvaluations_,
                currentUpgradeDomainProgress_,
                statusDetails_,
                commonUpgradeContextData_,
                publicUpgradeState_)
    
        private:
            std::wstring deploymentName_;
            Common::NamingUri applicationName_;
            UpgradeType::Enum upgradeType_;
            
            // upgrade policy
            RollingUpgradeMode::Enum rollingUpgradeMode_;
            bool forceRestart_;
            std::uint32_t replicaSetCheckTimeoutInSeconds_;
            RollingUpgradeMonitoringPolicy monitoringPolicy_;
            std::shared_ptr<ApplicationHealthPolicy> healthPolicy_;

            std::wstring targetAppTypeVersion_;
            ComposeDeploymentUpgradeState::Enum composeDeploymentUpgradeState_;
            FABRIC_COMPOSE_DEPLOYMENT_UPGRADE_STATE publicUpgradeState_;

            std::wstring inProgressUpgradeDomain_;
            std::wstring nextUpgradeDomain_;
            std::vector<std::wstring> completedUpgradeDomains_;
            std::vector<std::wstring> pendingUpgradeDomains_;
            std::uint64_t upgradeInstance_;
            Common::TimeSpan upgradeDuration_;
            Common::TimeSpan currentUpgradeDomainDuration_;
            std::vector<ServiceModel::HealthEvaluation> unhealthyEvaluations_;
            Reliability::UpgradeDomainProgress currentUpgradeDomainProgress_;
            std::wstring statusDetails_;
            
            Management::ClusterManager::CommonUpgradeContextData commonUpgradeContextData_;

            // JSON-only timestamps and status.
            // TODO: Start time is not accurate yet. Only in "Application Upgrade" scope.
            Common::DateTime startTime_;
            Common::DateTime failureTime_;
            std::wstring applicationStatusDetails_;

        static constexpr auto isRolling = [](auto const & model) { return model.upgradeType_ == ServiceModel::UpgradeType::Rolling; };

    public:
        static constexpr auto json_fields = std::tuple{
            "DeploymentName", &ComposeDeploymentUpgradeProgress::deploymentName_,
            "ApplicationName", Common::JsonWireMember<&ComposeDeploymentUpgradeProgress::applicationName_>{},
            "UpgradeState", Common::JsonWireMember<&ComposeDeploymentUpgradeProgress::publicUpgradeState_>{},
            "UpgradeStatusDetails", &ComposeDeploymentUpgradeProgress::statusDetails_,
            "UpgradeKind", Common::JsonWireMember<&ComposeDeploymentUpgradeProgress::upgradeType_>{},
            "RollingUpgradeMode", Common::JsonConditionalMember<&ComposeDeploymentUpgradeProgress::rollingUpgradeMode_, isRolling>{},
            "ForceRestart", Common::JsonConditionalMember<&ComposeDeploymentUpgradeProgress::forceRestart_, isRolling>{},
            "UpgradeReplicaSetCheckTimeoutInSeconds", Common::JsonConditionalMember<&ComposeDeploymentUpgradeProgress::replicaSetCheckTimeoutInSeconds_, isRolling>{},
            "MonitoringPolicy", Common::JsonConditionalMember<&ComposeDeploymentUpgradeProgress::monitoringPolicy_, isRolling>{},
            "ApplicationHealthPolicy", Common::JsonConditionalMember<&ComposeDeploymentUpgradeProgress::healthPolicy_,
                [](auto const & model) { return isRolling(model) && model.healthPolicy_ != nullptr; }>{},
            "TargetApplicationTypeVersion", &ComposeDeploymentUpgradeProgress::targetAppTypeVersion_,
            "UpgradeDuration", Common::JsonWireMember<&ComposeDeploymentUpgradeProgress::upgradeDuration_>{},
            "CurrentUpgradeDomainDuration", Common::JsonWireMember<&ComposeDeploymentUpgradeProgress::currentUpgradeDomainDuration_>{},
            "ApplicationUnhealthyEvaluations", &ComposeDeploymentUpgradeProgress::unhealthyEvaluations_,
            "CurrentUpgradeDomainProgress", &ComposeDeploymentUpgradeProgress::currentUpgradeDomainProgress_,
            "StartTimestampUtc", Common::JsonWireMember<&ComposeDeploymentUpgradeProgress::startTime_>{},
            "FailureTimestampUtc", Common::JsonWireMember<&ComposeDeploymentUpgradeProgress::failureTime_>{},
            "UpgradeDomainProgressAtFailure", [](auto & model) -> auto & {
                return model.commonUpgradeContextData_.get_UpgradeProgressAtFailure();
            },
            "ApplicationUpgradeStatusDetails", &ComposeDeploymentUpgradeProgress::applicationStatusDetails_};
    };
}
