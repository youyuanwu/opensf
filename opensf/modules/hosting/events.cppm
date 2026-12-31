// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include <cstdint>
#include "Hosting2/DeploymentTypes.h"
#include "Common/TraceEventMacros.h"

namespace Common
{
    class ActivityDescription;
    class FabricVersionInstance;
}

export module opensf.hosting.events;
import std;

export namespace Hosting2
{
    class HostingTraces
    {
    public:
        DECLARE_STRUCTURED_TRACE(ApplicationPackageDownloaded, std::wstring, std::wstring, std::wstring);
        DECLARE_STRUCTURED_TRACE(ServicePackageDownloaded, std::wstring, std::wstring, std::wstring);
        DECLARE_STRUCTURED_TRACE(ApplicationActivated, std::wstring, std::wstring, std::wstring, std::int64_t);
        DECLARE_STRUCTURED_TRACE(ApplicationDeactivated, std::wstring, std::wstring, std::wstring, std::int64_t);
        DECLARE_STRUCTURED_TRACE(ServicePackageActivated, std::wstring, std::wstring, std::wstring, std::int64_t);
        DECLARE_STRUCTURED_TRACE(ServicePackageDeactivated, std::wstring, std::wstring, std::wstring, std::int64_t);
        DECLARE_STRUCTURED_TRACE(ServiceTypeRegistered, std::wstring, std::uint64_t, std::wstring, std::wstring, std::wstring, std::wstring, std::wstring);
        DECLARE_STRUCTURED_TRACE(FabricRuntimeClosed, std::wstring, std::uint64_t, std::wstring, std::wstring, std::wstring, std::wstring);
        DECLARE_STRUCTURED_TRACE(ApplicationHostClosed, std::wstring, std::uint64_t, std::wstring, std::wstring, std::wstring);
        DECLARE_STRUCTURED_TRACE(AvailableContainerImages, std::wstring, std::wstring, std::int64_t);
        DECLARE_STRUCTURED_TRACE(ServiceTypeDisabled, std::wstring, std::uint64_t, std::wstring, std::wstring, std::wstring);
        DECLARE_STRUCTURED_TRACE(ServiceTypeEnabled, std::wstring, std::uint64_t, std::wstring, std::wstring, std::wstring);
        DECLARE_STRUCTURED_TRACE(NodeVersionUpgraded, std::wstring, std::wstring, Common::FabricVersionInstance, Common::FabricVersionInstance);
        DECLARE_STRUCTURED_TRACE(NodeVersionUpgradeFailed, std::wstring, std::wstring, Common::FabricVersionInstance, Common::FabricVersionInstance, Common::ErrorCode);
        DECLARE_STRUCTURED_TRACE(HostedServiceActivated, std::wstring, std::uint64_t);
        DECLARE_STRUCTURED_TRACE(HostedServiceActivationFailed, std::wstring, Common::ErrorCode);
        DECLARE_STRUCTURED_TRACE(HostedServiceDeactivated, std::wstring, std::uint64_t);
        DECLARE_STRUCTURED_TRACE(HostedServiceDeactivationFailed, std::wstring, std::uint64_t, Common::ErrorCode);
        DECLARE_STRUCTURED_TRACE(HostedServiceTerminated, std::wstring, std::int64_t);
        DECLARE_STRUCTURED_TRACE(HostedServiceUnexpectedTermination, std::wstring, std::wstring, std::int64_t, std::wstring);
        DECLARE_STRUCTURED_TRACE(ServicePackageActivatedNotifyDca, std::int32_t, std::wstring, std::wstring, std::wstring, std::wstring, std::wstring, std::wstring);
        DECLARE_STRUCTURED_TRACE(ServicePackageDeactivatedNotifyDca, std::int32_t, std::wstring, std::wstring, std::wstring);
        DECLARE_STRUCTURED_TRACE(ServicePackageUpgradedNotifyDca, std::int32_t, std::wstring, std::wstring, std::wstring, std::wstring, std::wstring, std::wstring);
        DECLARE_STRUCTURED_TRACE(HostedServiceActivationLimitExceeded, std::wstring, std::wstring);
        DECLARE_STRUCTURED_TRACE(ApplicationInstanceFolderDeletionSuccess, std::wstring, std::wstring);
        DECLARE_STRUCTURED_TRACE(ApplicationInstanceFolderDeletionFailed, std::wstring, std::wstring, Common::ErrorCode);
        DECLARE_STRUCTURED_TRACE(ApplicationTypeContentDeletionSuccess, std::wstring, std::wstring, std::wstring);
        DECLARE_STRUCTURED_TRACE(ApplicationTypeContentDeletionFailed, std::wstring, std::wstring, std::wstring, Common::ErrorCode);
        DECLARE_STRUCTURED_TRACE(ProcessUnexpectedTermination, std::wstring, std::wstring, std::int64_t, std::wstring, std::int64_t, Common::DateTime);
        DECLARE_STRUCTURED_TRACE(ContainerActivatedOperational, std::wstring, std::wstring, std::wstring, std::wstring, std::wstring, std::wstring);
        DECLARE_STRUCTURED_TRACE(ContainerDeactivatedOperational, std::wstring, std::wstring, std::wstring, std::wstring, std::wstring);
        DECLARE_STRUCTURED_TRACE(ActiveExecutablesAndContainersStats, std::int64_t, std::int64_t);
        DECLARE_STRUCTURED_TRACE(ContainerTerminated, std::wstring, std::wstring, std::wstring, std::wstring, std::wstring);
        DECLARE_STRUCTURED_TRACE(ContainerActivated, std::wstring, std::wstring, std::wstring, std::wstring, std::wstring, std::wstring);
        DECLARE_STRUCTURED_TRACE(ContainerDeactivated, std::wstring, std::wstring, std::wstring, std::wstring, std::wstring);
        DECLARE_APPLICATIONS_OPERATIONAL_TRACE(ContainerExitedOperational, std::wstring, std::wstring, std::wstring, bool, std::wstring, ServiceModel::EntryPointType::Trace, std::wstring, std::wstring, std::wstring, std::int64_t, bool, Common::DateTime);
        DECLARE_APPLICATIONS_OPERATIONAL_TRACE(ProcessExitedOperational, std::wstring, std::wstring, std::wstring, bool, std::wstring, ServiceModel::EntryPointType::Trace, std::wstring, std::int64_t, std::wstring, std::int64_t, bool, Common::DateTime);
        DECLARE_STRUCTURED_TRACE(ApplicationHostTerminated, std::wstring, std::uint64_t, Common::ActivityDescription);

        HostingTraces();
    };

    extern HostingTraces const hostingTrace;
}
