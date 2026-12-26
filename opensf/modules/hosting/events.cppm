// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include "Common/DateTime.h"
#include "Common/ErrorCode.h"
#include "Common/TraceEventWriter.h"
#include "ServiceModel/EntryPointType.h"

namespace Common
{
    class ActivityDescription;
    class FabricVersionInstance;
}

export module opensf.hosting.events;

export namespace Hosting2
{
    class HostingTraces
    {
    public:
        DECLARE_STRUCTURED_TRACE(ApplicationPackageDownloaded, std::wstring, std::wstring, std::wstring);
        DECLARE_STRUCTURED_TRACE(ServicePackageDownloaded, std::wstring, std::wstring, std::wstring);
        DECLARE_STRUCTURED_TRACE(ApplicationActivated, std::wstring, std::wstring, std::wstring, int64);
        DECLARE_STRUCTURED_TRACE(ApplicationDeactivated, std::wstring, std::wstring, std::wstring, int64);
        DECLARE_STRUCTURED_TRACE(ServicePackageActivated, std::wstring, std::wstring, std::wstring, int64);
        DECLARE_STRUCTURED_TRACE(ServicePackageDeactivated, std::wstring, std::wstring, std::wstring, int64);
        DECLARE_STRUCTURED_TRACE(ServiceTypeRegistered, std::wstring, uint64, std::wstring, std::wstring, std::wstring, std::wstring, std::wstring);
        DECLARE_STRUCTURED_TRACE(FabricRuntimeClosed, std::wstring, uint64, std::wstring, std::wstring, std::wstring, std::wstring);
        DECLARE_STRUCTURED_TRACE(ApplicationHostClosed, std::wstring, uint64, std::wstring, std::wstring, std::wstring);
        DECLARE_STRUCTURED_TRACE(AvailableContainerImages, std::wstring, std::wstring, int64);
        DECLARE_STRUCTURED_TRACE(ServiceTypeDisabled, std::wstring, uint64, std::wstring, std::wstring, std::wstring);
        DECLARE_STRUCTURED_TRACE(ServiceTypeEnabled, std::wstring, uint64, std::wstring, std::wstring, std::wstring);
        DECLARE_STRUCTURED_TRACE(NodeVersionUpgraded, std::wstring, std::wstring, Common::FabricVersionInstance, Common::FabricVersionInstance);
        DECLARE_STRUCTURED_TRACE(NodeVersionUpgradeFailed, std::wstring, std::wstring, Common::FabricVersionInstance, Common::FabricVersionInstance, Common::ErrorCode);
        DECLARE_STRUCTURED_TRACE(HostedServiceActivated, std::wstring, uint64);
        DECLARE_STRUCTURED_TRACE(HostedServiceActivationFailed, std::wstring, Common::ErrorCode);
        DECLARE_STRUCTURED_TRACE(HostedServiceDeactivated, std::wstring, uint64);
        DECLARE_STRUCTURED_TRACE(HostedServiceDeactivationFailed, std::wstring, uint64, Common::ErrorCode);
        DECLARE_STRUCTURED_TRACE(HostedServiceTerminated, std::wstring, int64);
        DECLARE_STRUCTURED_TRACE(HostedServiceUnexpectedTermination, std::wstring, std::wstring, int64, std::wstring);
        DECLARE_STRUCTURED_TRACE(ServicePackageActivatedNotifyDca, int32, std::wstring, std::wstring, std::wstring, std::wstring, std::wstring, std::wstring);
        DECLARE_STRUCTURED_TRACE(ServicePackageDeactivatedNotifyDca, int32, std::wstring, std::wstring, std::wstring);
        DECLARE_STRUCTURED_TRACE(ServicePackageUpgradedNotifyDca, int32, std::wstring, std::wstring, std::wstring, std::wstring, std::wstring, std::wstring);
        DECLARE_STRUCTURED_TRACE(HostedServiceActivationLimitExceeded, std::wstring, std::wstring);
        DECLARE_STRUCTURED_TRACE(ApplicationInstanceFolderDeletionSuccess, std::wstring, std::wstring);
        DECLARE_STRUCTURED_TRACE(ApplicationInstanceFolderDeletionFailed, std::wstring, std::wstring, Common::ErrorCode);
        DECLARE_STRUCTURED_TRACE(ApplicationTypeContentDeletionSuccess, std::wstring, std::wstring, std::wstring);
        DECLARE_STRUCTURED_TRACE(ApplicationTypeContentDeletionFailed, std::wstring, std::wstring, std::wstring, Common::ErrorCode);
        DECLARE_STRUCTURED_TRACE(ProcessUnexpectedTermination, std::wstring, std::wstring, int64, std::wstring, int64, Common::DateTime);
        DECLARE_STRUCTURED_TRACE(ContainerActivatedOperational, std::wstring, std::wstring, std::wstring, std::wstring, std::wstring, std::wstring);
        DECLARE_STRUCTURED_TRACE(ContainerDeactivatedOperational, std::wstring, std::wstring, std::wstring, std::wstring, std::wstring);
        DECLARE_STRUCTURED_TRACE(ActiveExecutablesAndContainersStats, int64, int64);
        DECLARE_STRUCTURED_TRACE(ContainerTerminated, std::wstring, std::wstring, std::wstring, std::wstring, std::wstring);
        DECLARE_STRUCTURED_TRACE(ContainerActivated, std::wstring, std::wstring, std::wstring, std::wstring, std::wstring, std::wstring);
        DECLARE_STRUCTURED_TRACE(ContainerDeactivated, std::wstring, std::wstring, std::wstring, std::wstring, std::wstring);
        DECLARE_APPLICATIONS_OPERATIONAL_TRACE(ContainerExitedOperational, std::wstring, std::wstring, std::wstring, bool, std::wstring, ServiceModel::EntryPointType::Trace, std::wstring, std::wstring, std::wstring, int64, bool, Common::DateTime);
        DECLARE_APPLICATIONS_OPERATIONAL_TRACE(ProcessExitedOperational, std::wstring, std::wstring, std::wstring, bool, std::wstring, ServiceModel::EntryPointType::Trace, std::wstring, int64, std::wstring, int64, bool, Common::DateTime);
        DECLARE_STRUCTURED_TRACE(ApplicationHostTerminated, std::wstring, uint64, Common::ActivityDescription);

        HostingTraces();
    };

    extern HostingTraces const hostingTrace;
}
