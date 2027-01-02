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
    class FabricUpgradeProgress
    {
    public:
        FabricUpgradeProgress() = default;
        Common::ErrorCode FromInternalInterface(Api::IUpgradeProgressResultPtr &upgDesc);

    private:
        std::wstring codeVersion_;
        std::wstring configVersion_;
        std::vector<UpgradeDomainStatus> upgradeDomainStatus_;
        FABRIC_UPGRADE_STATE upgradeState_ = FABRIC_UPGRADE_STATE_INVALID;
        std::wstring nextUpgradeDomain_;
        FABRIC_ROLLING_UPGRADE_MODE rollingUpgradeMode_ = FABRIC_ROLLING_UPGRADE_MODE_INVALID;
        std::shared_ptr<ServiceModel::FabricUpgradeDescriptionWrapper> upgradeDescription_;
        Common::TimeSpan upgradeDuration_ = Common::TimeSpan::Zero;
        Common::TimeSpan upgradeDomainDuration_ = Common::TimeSpan::Zero;
        std::vector<ServiceModel::HealthEvaluation> unhealthyEvaluations_;
        Reliability::UpgradeDomainProgress currentUpgradeDomainProgress_;
        Common::DateTime startTime_ = Common::DateTime::Zero;
        Common::DateTime failureTime_ = Common::DateTime::Zero;
        FABRIC_UPGRADE_FAILURE_REASON failureReason_ = FABRIC_UPGRADE_FAILURE_REASON_NONE;
        Reliability::UpgradeDomainProgress upgradeDomainProgressAtFailure_;

    public:
        static constexpr auto json_fields = std::tuple{
            "CodeVersion", &FabricUpgradeProgress::codeVersion_,
            "ConfigVersion", &FabricUpgradeProgress::configVersion_,
            "UpgradeDomains", &FabricUpgradeProgress::upgradeDomainStatus_,
            "UpgradeState", Common::JsonWireMember<&FabricUpgradeProgress::upgradeState_>{},
            "NextUpgradeDomain", &FabricUpgradeProgress::nextUpgradeDomain_,
            "RollingUpgradeMode", Common::JsonWireMember<&FabricUpgradeProgress::rollingUpgradeMode_>{},
            "UpgradeDescription", Common::JsonConditionalMember<&FabricUpgradeProgress::upgradeDescription_,
                [](auto const & model) { return model.upgradeDescription_ != nullptr; }>{},
            "UpgradeDurationInMilliseconds", Common::JsonWireMember<&FabricUpgradeProgress::upgradeDuration_>{},
            "UpgradeDomainDurationInMilliseconds", Common::JsonWireMember<&FabricUpgradeProgress::upgradeDomainDuration_>{},
            "UnhealthyEvaluations", &FabricUpgradeProgress::unhealthyEvaluations_,
            "CurrentUpgradeDomainProgress", &FabricUpgradeProgress::currentUpgradeDomainProgress_,
            "StartTimestampUtc", Common::JsonWireMember<&FabricUpgradeProgress::startTime_>{},
            "FailureTimestampUtc", Common::JsonWireMember<&FabricUpgradeProgress::failureTime_>{},
            "FailureReason", Common::JsonWireMember<&FabricUpgradeProgress::failureReason_>{},
            "UpgradeDomainProgressAtFailure", &FabricUpgradeProgress::upgradeDomainProgressAtFailure_};
    };
}
