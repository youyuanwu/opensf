// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ComponentRoot.h"
#include "api/definitions/InterfacePointers.h"
#include "ClientPointers.h"
#include "ServiceModel/UpgradeTypes.h"
#include "api/definitions/IApplicationUpgradeProgressResult.h"
#include "ApplicationUpgradeProgressResult.h"

import std;
import opensf.common.tracing;

using namespace Common;
using namespace Api;
using namespace ServiceModel;
using namespace Management::ClusterManager;
using namespace Client;

ApplicationUpgradeProgressResult::ApplicationUpgradeProgressResult(
    Management::ClusterManager::ApplicationUpgradeStatusDescription &&desc)
    : upgradeDescription_(std::move(desc))
{
}

NamingUri const& ApplicationUpgradeProgressResult::GetApplicationName()
{
    return upgradeDescription_.GetApplicationName();
}

std::wstring const& ApplicationUpgradeProgressResult::GetApplicationTypeName()
{
    return upgradeDescription_.GetApplicationTypeName();
}

std::wstring const& ApplicationUpgradeProgressResult::GetTargetApplicationTypeVersion()
{
    return upgradeDescription_.GetTargetApplicationTypeVersion();
}

ApplicationUpgradeState::Enum ApplicationUpgradeProgressResult::GetUpgradeState()
{
    return upgradeDescription_.GetUpgradeState();
}

ErrorCode ApplicationUpgradeProgressResult::GetUpgradeDomains(
    /* [out] */ std::wstring &inProgressDomain,
    /* [out] */ std::vector<std::wstring> &pendingDomains,
    /* [out] */ std::vector<std::wstring> &completedDomains)
{
    upgradeDescription_.GetUpgradeDomains(inProgressDomain, pendingDomains, completedDomains);

    return ErrorCode::Success();
}

ErrorCode ApplicationUpgradeProgressResult::GetChangedUpgradeDomains(
    IApplicationUpgradeProgressResultPtr const &previousProgress,
    /* [out] */ std::wstring &changedInProgressDomain,
    /* [out] */ std::vector<std::wstring> &changedCompletedDomains)
{
    std::wstring prevInProgress;
    std::vector<std::wstring> prevPending;
    std::vector<std::wstring> prevCompleted;
    auto error = previousProgress->GetUpgradeDomains(prevInProgress, prevPending, prevCompleted);
    if (!error.IsSuccess()) { return error; }

    upgradeDescription_.GetChangedUpgradeDomains(
        prevInProgress,
        prevCompleted,
        changedInProgressDomain,
        changedCompletedDomains);

    return ErrorCode::Success();
}

RollingUpgradeMode::Enum ApplicationUpgradeProgressResult::GetRollingUpgradeMode()
{
    return upgradeDescription_.GetRollingUpgradeMode();
}

std::wstring const& ApplicationUpgradeProgressResult::GetNextUpgradeDomain()
{
    return upgradeDescription_.GetNextUpgradeDomain();
}

std::uint64_t ApplicationUpgradeProgressResult::GetUpgradeInstance()
{
    return upgradeDescription_.GetUpgradeInstance();
}

std::shared_ptr<ApplicationUpgradeDescription> const & ApplicationUpgradeProgressResult::GetUpgradeDescription()
{
    return upgradeDescription_.GetUpgradeDescription();
}

TimeSpan const ApplicationUpgradeProgressResult::GetUpgradeDuration()
{
    return upgradeDescription_.GetUpgradeDuration();
}

TimeSpan const ApplicationUpgradeProgressResult::GetCurrentUpgradeDomainDuration()
{
    return upgradeDescription_.GetCurrentUpgradeDomainDuration();
}

std::vector<HealthEvaluation> const & ApplicationUpgradeProgressResult::GetHealthEvaluations() const
{
    return upgradeDescription_.GetHealthEvaluations();
}

Reliability::UpgradeDomainProgress const& ApplicationUpgradeProgressResult::GetCurrentUpgradeDomainProgress() const
{
    return upgradeDescription_.GetCurrentUpgradeDomainProgress();
}

Common::DateTime ApplicationUpgradeProgressResult::GetStartTime() const
{
    return upgradeDescription_.GetStartTime();
}

Common::DateTime ApplicationUpgradeProgressResult::GetFailureTime() const
{
    return upgradeDescription_.GetFailureTime();
}

Management::ClusterManager::UpgradeFailureReason::Enum ApplicationUpgradeProgressResult::GetFailureReason() const
{
    return upgradeDescription_.GetFailureReason();
}

Reliability::UpgradeDomainProgress const& ApplicationUpgradeProgressResult::GetUpgradeDomainProgressAtFailure() const
{
    return upgradeDescription_.GetUpgradeDomainProgressAtFailure();
}

std::wstring const & ApplicationUpgradeProgressResult::GetUpgradeStatusDetails() const
{
    return upgradeDescription_.GetUpgradeStatusDetails();
}

FABRIC_APPLICATION_UPGRADE_STATE ApplicationUpgradeProgressResult::ToPublicUpgradeState() const
{
    return upgradeDescription_.ToPublicUpgradeState();
}

void ApplicationUpgradeProgressResult::ToPublicUpgradeDomains(
    /* [in] */ Common::ScopedHeap & heap,
    /* [out] */ Common::ReferenceArray<FABRIC_UPGRADE_DOMAIN_STATUS_DESCRIPTION> & result) const
{
    upgradeDescription_.ToPublicUpgradeDomains(heap, result);
}

Common::ErrorCode ApplicationUpgradeProgressResult::ToPublicChangedUpgradeDomains(
    /* [in] */ Common::ScopedHeap & heap,
    IApplicationUpgradeProgressResultPtr const & previousProgress,
    /* [out] */ Common::ReferenceArray<FABRIC_UPGRADE_DOMAIN_STATUS_DESCRIPTION> & result) const
{
    std::wstring prevInProgress;
    std::vector<std::wstring> prevPending;
    std::vector<std::wstring> prevCompleted;
    auto error = previousProgress->GetUpgradeDomains(prevInProgress, prevPending, prevCompleted);
    if (!error.IsSuccess()) { return error; }

    return upgradeDescription_.ToPublicChangedUpgradeDomains(
        heap,
        previousProgress->GetApplicationName(),
        previousProgress->GetApplicationTypeName(),
        previousProgress->GetTargetApplicationTypeVersion(),
        prevInProgress,
        prevCompleted,
        result);
}

wchar_t const * ApplicationUpgradeProgressResult::ToPublicNextUpgradeDomain() const
{
    return upgradeDescription_.ToPublicNextUpgradeDomain();
}

void ApplicationUpgradeProgressResult::ToPublicApi(
    /* [in] */ Common::ScopedHeap & heap,
    /* [out] */ FABRIC_APPLICATION_UPGRADE_PROGRESS & result) const
{
    return upgradeDescription_.ToPublicApi(heap, result);
}
