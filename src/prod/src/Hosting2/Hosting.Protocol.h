// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <string>

//
// Header file defining the protocol messages
//

//
// Actor and Action definitions
//

namespace Hosting2
{
    namespace Protocol
    {
        namespace Actors
        {
        }

        namespace Actions
        {
            std::wstring const StartRegisterApplicationHostRequest = L"StartRegisterApplicationHostRequest";
            std::wstring const FinishRegisterApplicationHostRequest = L"FinishRegisterApplicationHostRequest";
            std::wstring const RegisterFabricRuntimeRequest = L"RegisterFabricRuntimeRequest";
            std::wstring const RegisterServiceTypeRequest = L"RegisterServiceTypeRequest";
            std::wstring const RegisterServiceTypeReply = L"RegisterServiceTypeReply";
            std::wstring const UnregisterFabricRuntimeRequest = L"UnregisterFabricRuntimeRequest";
            std::wstring const UnregisterApplicationHostRequest = L"UnregisterApplicationHostRequest";
            std::wstring const InvalidateLeaseRequest = L"InvalidateLeaseRequest";
            std::wstring const ActivateCodePackageRequest = L"ActivateCodePackageRequest";
            std::wstring const DeactivateCodePackageRequest = L"DeactivateCodePackageRequest";
            std::wstring const CodePackageTerminationNotificationRequest = L"CodePackageTerminationNotificationRequest";
            std::wstring const GetFabricProcessSidRequest = L"GetFabricProcessSidRequest";
            std::wstring const UpdateCodePackageContextRequest = L"UpdateCodePackageContextRequest";
            std::wstring const CodePackageEventNotification = L"CodePackageEventNotification";

            std::wstring const ConfigureSecurityPrincipalRequest = L"ConfigureSecurityPrincipalRequest";
            std::wstring const CleanupSecurityPrincipalRequest = L"CleanupSecurityPrincipalRequest";
            std::wstring const ConfigureCrashDumpRequest = L"ConfigureCrashDumpRequest";
            std::wstring const SetupPortSecurity = L"SetupPortSecurity";
            std::wstring const CleanupPortSecurity = L"CleanupPortSecurity";
            std::wstring const SetupResourceACLs = L"SetupResourceACLs";
            std::wstring const ActivateProcessRequest = L"CreateProcessRequest";
            std::wstring const InvokeContainerApiRequest = L"InvokeContainerApiRequest";
            std::wstring const ActivateContainerRequest = L"ActivateContainerRequest";
            std::wstring const DeactivateProcessRequest = L"DeactivateProcessRequest";
            std::wstring const DeactivateContainerRequest = L"DeactivateContainerRequest";
            std::wstring const TerminateProcessRequest = L"TerminateProcessRequest";
            std::wstring const ActivateHostedServiceRequest = L"ActivateHostedServiceRequest";
            std::wstring const DeactivateHostedServiceRequest = L"DeactivateHostedServiceRequest";
            std::wstring const RemoveSecurityPrincipalConfigurationRequest = L"RemoveSecurityPrincipalRequest";
            std::wstring const ServiceTerminatedNotificationRequest =L"ServiceTerminatedNotificationRequest";
            std::wstring const ContainerEventNotificationRequest = L"ContainerEventNotificationRequest";
            std::wstring const ContainerHealthCheckStatusChangeNotificationRequest = L"ContainerHealthCheckStatusChangeNotificationRequest";
            std::wstring const RegisterFabricActivatorClient = L"RegisterFabricActivatorClient";
            std::wstring const RegisterContainerActivatorService = L"RegisterContainerActivatorService";
            std::wstring const UnregisterFabricActivatorClient = L"UnregisterFabricActivatorClient";
            std::wstring const FabricUpgradeRequest = L"FabricUpgradeRequest";
            std::wstring const CreateSymbolicLinkRequest = L"CreateSymbolicLink";
            std::wstring const ConfigureSharedFolderACL = L"ConfigureSharedFolderACL";
            std::wstring const ConfigureSMBShare = L"ConfigureSMBShare";
            std::wstring const CleanupApplicationLocalGroup = L"CleanupApplicationLocalGroup";
#if defined(PLATFORM_UNIX)
            std::wstring const DeleteApplicationFolder = L"DeleteApplicationFolder";
#endif
            std::wstring const ConfigureContainerCertificateExport = L"ConfigureContainerCertificateExport";
            std::wstring const CleanupContainerCertificateExport = L"CleanupContainerCertificateExport";
            std::wstring const DisableNodeRequest = L"DisableNodeRequest";
            std::wstring const EnableNodeRequest = L"EnableNodeRequest";
            std::wstring const NodeDisabledNotification = L"NodeDisabledNotification";
            std::wstring const NodeEnabledNotification = L"NodeEnabledNotification";
            std::wstring const DownloadContainerImages = L"DownloadContainerImages";
            std::wstring const ContainerUpdateRoutes = L"ContainerUpdateRoutes";
            std::wstring const DeleteContainerImages = L"DeleteContainerImages";
            std::wstring const GetContainerInfo = L"GetContainerInfo";
            std::wstring const ConfigureNodeForDnsService = L"ConfigureNodeForDnsService";
            std::wstring const AssignIpAddresses = L"AssignIpAddresses";
            std::wstring const ManageOverlayNetworkResources = L"ManageOverlayNetworkResources";
            std::wstring const UpdateOverlayNetworkRoutes = L"UpdateOverlayNetworkRoutes";
            std::wstring const GetOverlayNetworkDefinition = L"GetOverlayNetworkDefinition";
            std::wstring const DeleteOverlayNetworkDefinition = L"DeleteOverlayNetworkDefinition";
            std::wstring const PublishNetworkTablesRequest = L"PublishNetworkTablesRequest";
            std::wstring const SetupContainerGroup = L"SetupContainerGroup";
            std::wstring const ConfigureEndpointCertificatesAndFirewallPolicy = L"ConfigureEndpointCertificatesAndFirewallPolicy";
            std::wstring const GetImages = L"GetImages"; // Header for GetImages request from FabricActivatorClient
            std::wstring const DockerProcessTerminatedNotificationRequest = L"DockerProcessTerminatedNotificationRequest";
            std::wstring const ApplicationHostCodePackageOperationRequest = L"ApplicationHostCodePackageOperationRequest";
            std::wstring const GetNetworkDeployedCodePackages = L"GetNetworkDeployedCodePackages";
            std::wstring const GetDeployedNetworks = L"GetDeployedNetworks";
        }
    }
}

