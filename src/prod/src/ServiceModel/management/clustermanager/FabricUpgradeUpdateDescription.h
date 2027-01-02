// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace Management
{
    namespace ClusterManager
    {
        class FabricUpgradeUpdateDescription 
            : public Serialization::FabricSerializable
        {
            DEFAULT_COPY_CONSTRUCTOR(FabricUpgradeUpdateDescription)
        public:

            FabricUpgradeUpdateDescription();
            FabricUpgradeUpdateDescription(FabricUpgradeUpdateDescription &&);

            __declspec(property(get=get_UpgradeType)) ServiceModel::UpgradeType::Enum const & UpgradeType;
            __declspec(property(get=get_UpdateDescription)) std::shared_ptr<ServiceModel::RollingUpgradeUpdateDescription> const & UpdateDescription;
            __declspec(property(get=get_HealthPolicy)) std::shared_ptr<ServiceModel::ClusterHealthPolicy> const & HealthPolicy;
            __declspec(property(get=get_EnableDeltaHealthEvaluation)) std::shared_ptr<bool> const & EnableDeltaHealthEvaluation;
            __declspec(property(get=get_UpgradeHealthPolicy)) std::shared_ptr<ServiceModel::ClusterUpgradeHealthPolicy> const & UpgradeHealthPolicy;
            __declspec(property(get=get_ApplicationHealthPolicies)) ServiceModel::ApplicationHealthPolicyMapSPtr const & ApplicationHealthPolicies;

            ServiceModel::UpgradeType::Enum const & get_UpgradeType() const { return upgradeType_; }
            std::shared_ptr<ServiceModel::RollingUpgradeUpdateDescription> const & get_UpdateDescription() const { return updateDescription_; }
            std::shared_ptr<ServiceModel::ClusterHealthPolicy> const & get_HealthPolicy() const { return healthPolicy_; }
            std::shared_ptr<bool> const & get_EnableDeltaHealthEvaluation() const { return enableDeltaHealthEvaluation_; }
            std::shared_ptr<ServiceModel::ClusterUpgradeHealthPolicy> const & get_UpgradeHealthPolicy() const { return upgradeHealthPolicy_; }
            ServiceModel::ApplicationHealthPolicyMapSPtr const& get_ApplicationHealthPolicies() const { return applicationHealthPolicies_; }

            bool operator == (FabricUpgradeUpdateDescription const & other) const;
            bool operator != (FabricUpgradeUpdateDescription const & other) const;

            void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

            bool HasUpdates() const;

            Common::ErrorCode FromPublicApi(FABRIC_UPGRADE_UPDATE_DESCRIPTION const &);

            FABRIC_FIELDS_06(
                upgradeType_, 
                updateDescription_,
                healthPolicy_,
                enableDeltaHealthEvaluation_,
                upgradeHealthPolicy_,
                applicationHealthPolicies_);

        private:

            friend class ModifyUpgradeHelper;

            ServiceModel::UpgradeType::Enum upgradeType_;
            std::shared_ptr<ServiceModel::RollingUpgradeUpdateDescription> updateDescription_;
            std::shared_ptr<ServiceModel::ClusterHealthPolicy> healthPolicy_;
            std::shared_ptr<bool> enableDeltaHealthEvaluation_;
            std::shared_ptr<ServiceModel::ClusterUpgradeHealthPolicy> upgradeHealthPolicy_;
            ServiceModel::ApplicationHealthPolicyMapSPtr applicationHealthPolicies_;

            static constexpr auto isRolling = [](auto const & model) { return model.upgradeType_ == ServiceModel::UpgradeType::Rolling; };

        public:
            static constexpr auto json_fields = std::tuple{
                "UpgradeKind", Common::JsonWireMember<&FabricUpgradeUpdateDescription::upgradeType_>{},
                "UpdateDescription", Common::JsonConditionalMember<&FabricUpgradeUpdateDescription::updateDescription_,
                    [](auto const & model) { return isRolling(model) && model.updateDescription_ != nullptr; }>{},
                "ClusterHealthPolicy", Common::JsonConditionalMember<&FabricUpgradeUpdateDescription::healthPolicy_,
                    [](auto const & model) { return isRolling(model) && model.healthPolicy_ != nullptr; }>{},
                "EnableDeltaHealthEvaluation", Common::JsonConditionalMember<&FabricUpgradeUpdateDescription::enableDeltaHealthEvaluation_,
                    [](auto const & model) { return isRolling(model) && model.enableDeltaHealthEvaluation_ != nullptr; }>{},
                "ClusterUpgradeHealthPolicy", Common::JsonConditionalMember<&FabricUpgradeUpdateDescription::upgradeHealthPolicy_,
                    [](auto const & model) { return isRolling(model) && model.upgradeHealthPolicy_ != nullptr; }>{},
                "ApplicationHealthPolicyMap", Common::JsonConditionalMember<&FabricUpgradeUpdateDescription::applicationHealthPolicies_,
                    [](auto const & model) { return isRolling(model) && model.applicationHealthPolicies_ != nullptr; }>{}};
        };
    }
}
