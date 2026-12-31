// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

#include <cstdint>

namespace Api
{
    class IApplicationUpgradeProgressResult
    {
    public:
        virtual ~IApplicationUpgradeProgressResult() {};

        virtual Common::NamingUri const& GetApplicationName() = 0;

        virtual std::wstring const& GetApplicationTypeName() = 0;

        virtual std::wstring const& GetTargetApplicationTypeVersion() = 0;

        virtual Management::ClusterManager::ApplicationUpgradeState::Enum GetUpgradeState() = 0;
        
        virtual Common::ErrorCode GetUpgradeDomains(
            /* [out] */ std::wstring &inProgressDomain,
            /* [out] */ std::vector<std::wstring> &pendingDomains,
            /* [out] */ std::vector<std::wstring> &completedDomains) = 0;

        virtual Common::ErrorCode GetChangedUpgradeDomains(
            IApplicationUpgradeProgressResultPtr const &previousProgress,
            /* [out] */ std::wstring &changedInProgressDomain,
            /* [out] */ std::vector<std::wstring> &changedCompletedDomains) = 0;

        virtual ServiceModel::RollingUpgradeMode::Enum GetRollingUpgradeMode() = 0;

        virtual std::wstring const& GetNextUpgradeDomain() = 0;

        virtual std::uint64_t GetUpgradeInstance() = 0;

        virtual std::shared_ptr<Management::ClusterManager::ApplicationUpgradeDescription> const & GetUpgradeDescription() = 0;

        virtual Common::TimeSpan const GetUpgradeDuration() = 0;

        virtual Common::TimeSpan const GetCurrentUpgradeDomainDuration() = 0;

        virtual std::vector<ServiceModel::HealthEvaluation> const & GetHealthEvaluations() const = 0;

        virtual Reliability::UpgradeDomainProgress const& GetCurrentUpgradeDomainProgress() const = 0;

        // Expose CommonContextData members

        virtual Common::DateTime GetStartTime() const = 0;

        virtual Common::DateTime GetFailureTime() const = 0;

        virtual Management::ClusterManager::UpgradeFailureReason::Enum GetFailureReason() const = 0;

        virtual Reliability::UpgradeDomainProgress const& GetUpgradeDomainProgressAtFailure() const = 0;

        virtual std::wstring const & GetUpgradeStatusDetails() const = 0;

        // Public API conversions

        virtual FABRIC_APPLICATION_UPGRADE_STATE ToPublicUpgradeState() const = 0;

        virtual void ToPublicUpgradeDomains(
            /* [in] */ Common::ScopedHeap &,
            /* [out] */ Common::ReferenceArray<FABRIC_UPGRADE_DOMAIN_STATUS_DESCRIPTION> &) const = 0;

        virtual Common::ErrorCode ToPublicChangedUpgradeDomains(
            /* [in] */ Common::ScopedHeap &,
            IApplicationUpgradeProgressResultPtr const &,
            /* [out] */ Common::ReferenceArray<FABRIC_UPGRADE_DOMAIN_STATUS_DESCRIPTION> &) const = 0;

        virtual wchar_t const * ToPublicNextUpgradeDomain() const = 0;

        virtual void ToPublicApi(/* [in] */ Common::ScopedHeap &, /* [out] */ FABRIC_APPLICATION_UPGRADE_PROGRESS &) const = 0;
    };
}
