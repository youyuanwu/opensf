// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>
#include "httpgateway/UpgradeDomainStatus.h"

namespace HttpGateway
{
    //
    // This is type used to send the data from the internal interface as JSON stream.
    //
    class ApplicationUpgradeProgress
    {
    public:
        ApplicationUpgradeProgress() = default;
        Common::ErrorCode FromInternalInterface(Api::IApplicationUpgradeProgressResultPtr &appUpgDesc);

    private:
        std::wstring applicationName_;
        std::wstring applicationTypeName_;
        std::wstring targetApplicationTypeVersion_;
        std::vector<UpgradeDomainStatus> upgradeDomainStatus_;
        FABRIC_APPLICATION_UPGRADE_STATE upgradeState_ = FABRIC_APPLICATION_UPGRADE_STATE_INVALID;
        std::wstring nextUpgradeDomain_;
        FABRIC_ROLLING_UPGRADE_MODE rollingUpgradeMode_ = FABRIC_ROLLING_UPGRADE_MODE_INVALID;
        std::shared_ptr<ServiceModel::ApplicationUpgradeDescriptionWrapper> upgradeDescription_;
        Common::TimeSpan upgradeDuration_ = Common::TimeSpan::Zero;
        Common::TimeSpan upgradeDomainDuration_ = Common::TimeSpan::Zero;
        std::vector<ServiceModel::HealthEvaluation> unhealthyEvaluations_;
        Reliability::UpgradeDomainProgress currentUpgradeDomainProgress_;
        Common::DateTime startTime_ = Common::DateTime::Zero;
        Common::DateTime failureTime_ = Common::DateTime::Zero;
        FABRIC_UPGRADE_FAILURE_REASON failureReason_ = FABRIC_UPGRADE_FAILURE_REASON_NONE;
        Reliability::UpgradeDomainProgress upgradeDomainProgressAtFailure_;
        std::wstring upgradeStatusDetails_;

    public:
        static constexpr auto json_fields = std::tuple{
            "Name", &ApplicationUpgradeProgress::applicationName_,
            "TypeName", &ApplicationUpgradeProgress::applicationTypeName_,
            "TargetApplicationTypeVersion", &ApplicationUpgradeProgress::targetApplicationTypeVersion_,
            "UpgradeDomains", &ApplicationUpgradeProgress::upgradeDomainStatus_,
            "UpgradeState", Common::JsonWireMember<&ApplicationUpgradeProgress::upgradeState_>{},
            "NextUpgradeDomain", &ApplicationUpgradeProgress::nextUpgradeDomain_,
            "RollingUpgradeMode", Common::JsonWireMember<&ApplicationUpgradeProgress::rollingUpgradeMode_>{},
            "UpgradeDescription", Common::JsonConditionalMember<&ApplicationUpgradeProgress::upgradeDescription_,
                [](auto const & model) { return model.upgradeDescription_ != nullptr; }>{},
            "UpgradeDurationInMilliseconds", Common::JsonWireMember<&ApplicationUpgradeProgress::upgradeDuration_>{},
            "UpgradeDomainDurationInMilliseconds", Common::JsonWireMember<&ApplicationUpgradeProgress::upgradeDomainDuration_>{},
            "UnhealthyEvaluations", &ApplicationUpgradeProgress::unhealthyEvaluations_,
            "CurrentUpgradeDomainProgress", &ApplicationUpgradeProgress::currentUpgradeDomainProgress_,
            "StartTimestampUtc", Common::JsonWireMember<&ApplicationUpgradeProgress::startTime_>{},
            "FailureTimestampUtc", Common::JsonWireMember<&ApplicationUpgradeProgress::failureTime_>{},
            "FailureReason", Common::JsonWireMember<&ApplicationUpgradeProgress::failureReason_>{},
            "UpgradeDomainProgressAtFailure", &ApplicationUpgradeProgress::upgradeDomainProgressAtFailure_,
            "UpgradeStatusDetails", &ApplicationUpgradeProgress::upgradeStatusDetails_};
    };
}
