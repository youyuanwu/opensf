// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace HttpGateway
{
    //
    // This is type used to send the data from the internal interface as JSON stream.
    //
    class FabricUpgradeProgress : public Common::IFabricJsonSerializable
    {
    public:
        FabricUpgradeProgress();
        Common::ErrorCode FromInternalInterface(Api::IUpgradeProgressResultPtr &upgDesc);

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Field(ServiceModel::Constants::CodeVersion, codeVersion_);
                fields.Field(ServiceModel::Constants::ConfigVersion, configVersion_);
                fields.Field(ServiceModel::Constants::UpgradeDomains, upgradeDomainStatus_);
                fields.Enum(ServiceModel::Constants::UpgradeState, upgradeState_);
                fields.Field(ServiceModel::Constants::NextUpgradeDomain, nextUpgradeDomain_);
                fields.Enum(ServiceModel::Constants::RollingUpgradeMode, rollingUpgradeMode_);
                fields.Field(ServiceModel::Constants::UpgradeDescription, upgradeDescription_);
                fields.Field(ServiceModel::Constants::UpgradeDurationInMilliseconds, upgradeDuration_);
                fields.Field(ServiceModel::Constants::UpgradeDomainDurationInMilliseconds, upgradeDomainDuration_);
                fields.Field(ServiceModel::Constants::UnhealthyEvaluations, unhealthyEvaluations_);
                fields.Field(ServiceModel::Constants::CurrentUpgradeDomainProgress, currentUpgradeDomainProgress_);
                fields.Field(ServiceModel::Constants::StartTimestampUtc, startTime_);
                fields.Field(ServiceModel::Constants::FailureTimestampUtc, failureTime_);
                fields.Enum(ServiceModel::Constants::FailureReason, failureReason_);
                fields.Field(ServiceModel::Constants::UpgradeDomainProgressAtFailure, upgradeDomainProgressAtFailure_);
            }

    private:
        class UpgradeDomainStatus;

        std::wstring codeVersion_;
        std::wstring configVersion_;
        std::vector<UpgradeDomainStatus> upgradeDomainStatus_;
        FABRIC_UPGRADE_STATE upgradeState_;
        std::wstring nextUpgradeDomain_;
        FABRIC_ROLLING_UPGRADE_MODE rollingUpgradeMode_;
        std::shared_ptr<ServiceModel::FabricUpgradeDescriptionWrapper> upgradeDescription_;
        Common::TimeSpan upgradeDuration_;
        Common::TimeSpan upgradeDomainDuration_;
        std::vector<ServiceModel::HealthEvaluation> unhealthyEvaluations_;
        Reliability::UpgradeDomainProgress currentUpgradeDomainProgress_;
        Common::DateTime startTime_;
        Common::DateTime failureTime_;
        FABRIC_UPGRADE_FAILURE_REASON failureReason_;
        Reliability::UpgradeDomainProgress upgradeDomainProgressAtFailure_;

        class UpgradeDomainStatus : public Common::IFabricJsonSerializable
        {
        public:

            UpgradeDomainStatus() {};

            UpgradeDomainStatus(std::wstring const& domainName, FABRIC_UPGRADE_DOMAIN_STATE const& state)
                : name_(domainName)
                , state_(state)
            {}

            __declspec(property(get=get_Name)) std::wstring &Name;
            __declspec(property(get=get_State)) FABRIC_UPGRADE_DOMAIN_STATE &State;

            std::wstring const& get_Name() const { return name_; }
            FABRIC_UPGRADE_DOMAIN_STATE const& get_State() const { return state_; }

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Field(ServiceModel::Constants::Name, name_);
                fields.Enum(ServiceModel::Constants::State, state_);
            }

        private:
            std::wstring name_;
            FABRIC_UPGRADE_DOMAIN_STATE state_;
        };
    };

}
