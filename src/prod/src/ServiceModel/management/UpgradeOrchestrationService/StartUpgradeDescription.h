// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <tuple>

namespace Management
{
    namespace UpgradeOrchestrationService
    {
        class StartUpgradeDescription
            : public Serialization::FabricSerializable
        {
        public:

            StartUpgradeDescription();
            StartUpgradeDescription(
                std::wstring  &,
                Common::TimeSpan const &,
                Common::TimeSpan const &,
                Common::TimeSpan const &,
                Common::TimeSpan const &,
                Common::TimeSpan const &,
                unsigned char &,
                unsigned char &,
                unsigned char &,
                unsigned char &,
                ServiceModel::ApplicationHealthPolicyMap &&);

            StartUpgradeDescription & operator = (StartUpgradeDescription const & other) = default;
            StartUpgradeDescription(StartUpgradeDescription const &);
            StartUpgradeDescription(StartUpgradeDescription &&);

            __declspec(property(get = get_ClusterConfig)) std::wstring  const & ClusterConfig;
            __declspec(property(get = get_HealthCheckRetryTimeout)) Common::TimeSpan const HealthCheckRetryTimeout;
            __declspec(property(get = get_HealthCheckWaitDurationInSeconds)) Common::TimeSpan const HealthCheckWaitDurationInSeconds;
            __declspec(property(get = get_HealthCheckStableDurationInSeconds)) Common::TimeSpan const HealthCheckStableDurationInSeconds;
            __declspec(property(get = get_UpgradeDomainTimeoutInSeconds)) Common::TimeSpan const UpgradeDomainTimeoutInSeconds;
            __declspec(property(get = get_UpgradeTimeoutInSeconds)) Common::TimeSpan const UpgradeTimeoutInSeconds;
            __declspec(property(get = get_MaxPercentUnhealthyApplications)) unsigned char MaxPercentUnhealthyApplications;
            inline unsigned char get_MaxPercentUnhealthyApplications() const { return maxPercentUnhealthyApplications_; }
            __declspec(property(get = get_MaxPercentUnhealthyNodes)) unsigned char MaxPercentUnhealthyNodes;
            inline unsigned char get_MaxPercentUnhealthyNodes() const { return maxPercentUnhealthyNodes_; }
            __declspec(property(get = get_MaxPercentDeltaUnhealthyNodes)) unsigned char MaxPercentDeltaUnhealthyNodes;
            inline unsigned char get_MaxPercentDeltaUnhealthyNodes() const { return maxPercentDeltaUnhealthyNodes_; }
            __declspec(property(get = get_MaxPercentUpgradeDomainDeltaUnhealthyNodes)) unsigned char MaxPercentUpgradeDomainDeltaUnhealthyNodes;
            inline unsigned char get_MaxPercentUpgradeDomainDeltaUnhealthyNodes() const { return maxPercentUpgradeDomainDeltaUnhealthyNodes_; }
            __declspec(property(get = get_ApplicationHealthPolicies)) ServiceModel::ApplicationHealthPolicyMap ApplicationHealthPolicies;
            inline ServiceModel::ApplicationHealthPolicyMap get_ApplicationHealthPolicies() const { return applicationHealthPolicies_; }

            std::wstring  const & get_ClusterConfig() const { return clusterConfig_; }
            Common::TimeSpan const get_HealthCheckRetryTimeout() const { return healthCheckRetryTimeout_; }
            Common::TimeSpan const get_HealthCheckWaitDuration() const { return healthCheckWaitDuration_; }
            Common::TimeSpan const get_HealthCheckStableDuration() const { return healthCheckStableDuration_; }
            Common::TimeSpan const get_UpgradeDomainTimeout() const { return upgradeDomainTimeout_; }
            Common::TimeSpan const get_UpgradeTimeout() const { return upgradeTimeout_; }

            bool operator == (StartUpgradeDescription const & other) const;
            bool operator != (StartUpgradeDescription const & other) const;

            void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

            Common::ErrorCode FromPublicApi(FABRIC_START_UPGRADE_DESCRIPTION const &);
            void ToPublicApi(/* [in] */ Common::ScopedHeap & heap, /* [out] */ FABRIC_START_UPGRADE_DESCRIPTION &) const;

            FABRIC_FIELDS_11(
                clusterConfig_,
                healthCheckRetryTimeout_,
                healthCheckWaitDuration_,
                healthCheckStableDuration_,
                upgradeDomainTimeout_,
                upgradeTimeout_,
                maxPercentUnhealthyApplications_,
                maxPercentUnhealthyNodes_,
                maxPercentDeltaUnhealthyNodes_,
                maxPercentUpgradeDomainDeltaUnhealthyNodes_,
                applicationHealthPolicies_);

        private:
            std::wstring  clusterConfig_;
            Common::TimeSpan healthCheckRetryTimeout_;
            Common::TimeSpan healthCheckWaitDuration_;
            Common::TimeSpan healthCheckStableDuration_;
            Common::TimeSpan upgradeDomainTimeout_;
            Common::TimeSpan upgradeTimeout_;
            unsigned char maxPercentUnhealthyApplications_;
            unsigned char maxPercentUnhealthyNodes_;
            unsigned char maxPercentDeltaUnhealthyNodes_;
            unsigned char maxPercentUpgradeDomainDeltaUnhealthyNodes_;

            Common::TimeSpan FromPublicTimeInSeconds(std::uint32_t time);
            std::uint32_t ToPublicTimeInSeconds(Common::TimeSpan const & time) const;

            ServiceModel::ApplicationHealthPolicyMap applicationHealthPolicies_;

        public:
            static constexpr auto json_fields = std::tuple{
                "ClusterConfig", &StartUpgradeDescription::clusterConfig_,
                "HealthCheckRetryTimeout", Common::JsonWireMember<&StartUpgradeDescription::healthCheckRetryTimeout_>{},
                "HealthCheckWaitDurationInSeconds", Common::JsonWireMember<&StartUpgradeDescription::healthCheckWaitDuration_>{},
                "HealthCheckStableDurationInSeconds", Common::JsonWireMember<&StartUpgradeDescription::healthCheckStableDuration_>{},
                "UpgradeDomainTimeoutInSeconds", Common::JsonWireMember<&StartUpgradeDescription::upgradeDomainTimeout_>{},
                "UpgradeTimeoutInSeconds", Common::JsonWireMember<&StartUpgradeDescription::upgradeTimeout_>{},
                "MaxPercentUnhealthyApplications", Common::JsonWireMember<&StartUpgradeDescription::maxPercentUnhealthyApplications_>{},
                "MaxPercentUnhealthyNodes", Common::JsonWireMember<&StartUpgradeDescription::maxPercentUnhealthyNodes_>{},
                "MaxPercentDeltaUnhealthyNodes", Common::JsonWireMember<&StartUpgradeDescription::maxPercentDeltaUnhealthyNodes_>{},
                "MaxPercentUpgradeDomainDeltaUnhealthyNodes", Common::JsonWireMember<&StartUpgradeDescription::maxPercentUpgradeDomainDeltaUnhealthyNodes_>{},
                "ApplicationHealthPolicies", &StartUpgradeDescription::applicationHealthPolicies_};
        };
    }
}
