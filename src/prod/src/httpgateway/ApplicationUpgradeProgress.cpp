// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "stdafx.h"

using namespace Common;
using namespace Api;
using namespace Management::ClusterManager;
using namespace ServiceModel;
using namespace Naming;
using namespace HttpGateway;

ErrorCode ApplicationUpgradeProgress::FromInternalInterface(IApplicationUpgradeProgressResultPtr &resultPtr)
{
    applicationName_ = resultPtr->GetApplicationName().ToString();
    applicationTypeName_ = resultPtr->GetApplicationTypeName();
    targetApplicationTypeVersion_ = resultPtr->GetTargetApplicationTypeVersion();

    wstring inProgressDomain;
    vector<wstring> pendingDomains;
    vector<wstring> completedDomains;

    auto err = resultPtr->GetUpgradeDomains(inProgressDomain, pendingDomains, completedDomains);
    if (!err.IsSuccess()) { return err; }

    upgradeState_ = resultPtr->ToPublicUpgradeState();

    if (!inProgressDomain.empty())
    {
        upgradeDomainStatus_.emplace_back(inProgressDomain, FABRIC_UPGRADE_DOMAIN_STATE_IN_PROGRESS);
    }

    for (auto itr = pendingDomains.begin(); itr != pendingDomains.end(); itr++)
    {
        upgradeDomainStatus_.emplace_back(*itr, FABRIC_UPGRADE_DOMAIN_STATE_PENDING);
    }

    for (auto itr = completedDomains.begin(); itr != completedDomains.end(); itr++)
    {
        upgradeDomainStatus_.emplace_back(*itr, FABRIC_UPGRADE_DOMAIN_STATE_COMPLETED);
    }

    nextUpgradeDomain_ = resultPtr->GetNextUpgradeDomain();

    rollingUpgradeMode_ = RollingUpgradeMode::ToPublicApi(resultPtr->GetRollingUpgradeMode());

    if (resultPtr->GetUpgradeDescription())
    {
        upgradeDescription_ = make_shared<ApplicationUpgradeDescriptionWrapper>();

        resultPtr->GetUpgradeDescription()->ToWrapper(*upgradeDescription_);
    }

    upgradeDuration_ = resultPtr->GetUpgradeDuration();

    upgradeDomainDuration_ = resultPtr->GetCurrentUpgradeDomainDuration();

    unhealthyEvaluations_ = resultPtr->GetHealthEvaluations();

    currentUpgradeDomainProgress_ = resultPtr->GetCurrentUpgradeDomainProgress();

    startTime_ = resultPtr->GetStartTime();
    
    failureTime_ = resultPtr->GetFailureTime();

    failureReason_ = UpgradeFailureReason::ToPublicApi(resultPtr->GetFailureReason());

    upgradeDomainProgressAtFailure_ = resultPtr->GetUpgradeDomainProgressAtFailure();

    upgradeStatusDetails_ = resultPtr->GetUpgradeStatusDetails();

    return ErrorCode::Success();
}
